#include "../include/semantic.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <regex>
#include <set>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace {
const std::unordered_set<std::string> PYTHON_KEYWORDS = {
    "False", "None", "True", "and", "as", "assert", "async", "await", "break",
    "class", "continue", "def", "del", "elif", "else", "except", "finally",
    "for", "from", "global", "if", "import", "in", "is", "lambda", "nonlocal",
    "not", "or", "pass", "raise", "return", "try", "while", "with", "yield"
};

const std::unordered_set<std::string> PYTHON_BUILTINS = {
    "print", "input", "len", "range", "int", "float", "str", "bool", "list",
    "dict", "set", "tuple", "enumerate", "zip", "open", "abs", "min", "max",
    "sum", "map", "filter", "sorted", "reversed", "any", "all", "type"
};

struct SymbolInfo {
    bool initialized;
};

struct PendingScope {
    int parent_indent;
    std::vector<std::string> initialized_names;
};

typedef std::unordered_map<std::string, SymbolInfo> Scope;

std::vector<std::string> split_lines(const std::string& source) {
    std::vector<std::string> lines;
    std::stringstream stream(source);
    std::string line;
    while (std::getline(stream, line)) {
        lines.push_back(line);
    }
    if (!source.empty() && source[source.size() - 1] == '\n') {
        lines.push_back("");
    }
    return lines;
}

std::string trim(const std::string& value) {
    std::size_t start = 0;
    while (start < value.size() && std::isspace(static_cast<unsigned char>(value[start]))) {
        start++;
    }
    std::size_t end = value.size();
    while (end > start && std::isspace(static_cast<unsigned char>(value[end - 1]))) {
        end--;
    }
    return value.substr(start, end - start);
}

int count_indent_columns(const std::string& line) {
    int columns = 0;
    for (std::size_t index = 0; index < line.size(); ++index) {
        if (line[index] == ' ') {
            columns++;
        } else if (line[index] == '\t') {
            columns += 4;
        } else {
            break;
        }
    }
    return columns;
}

bool starts_with(const std::string& value, const std::string& prefix) {
    return value.size() >= prefix.size() && value.compare(0, prefix.size(), prefix) == 0;
}

void add_error(std::vector<pycompiler::CompilerError>& errors, std::set<std::string>& seen, int line, int column, const std::string& message) {
    std::ostringstream key;
    key << line << ':' << message;
    if (seen.count(key.str())) {
        return;
    }
    seen.insert(key.str());
    errors.push_back({line, column, message});
}

std::string scrub_literals(const std::string& text) {
    std::string result;
    result.reserve(text.size());
    bool in_string = false;
    char quote = '\0';
    bool escaped = false;

    for (std::size_t index = 0; index < text.size(); ++index) {
        char ch = text[index];
        if (in_string) {
            if (escaped) {
                escaped = false;
                result.push_back(' ');
                continue;
            }
            if (ch == '\\') {
                escaped = true;
                result.push_back(' ');
                continue;
            }
            if (ch == quote) {
                in_string = false;
                result.push_back(ch);
                continue;
            }
            result.push_back(' ');
            continue;
        }

        if (ch == '"' || ch == '\'') {
            in_string = true;
            quote = ch;
            result.push_back(ch);
            continue;
        }

        result.push_back(ch);
    }

    return result;
}

bool is_identifier_start(char ch) {
    return std::isalpha(static_cast<unsigned char>(ch)) || ch == '_';
}

bool is_identifier_part(char ch) {
    return std::isalnum(static_cast<unsigned char>(ch)) || ch == '_';
}

std::vector<std::string> extract_identifiers(const std::string& text) {
    std::vector<std::string> identifiers;
    for (std::size_t index = 0; index < text.size();) {
        if (!is_identifier_start(text[index])) {
            index++;
            continue;
        }

        std::size_t start = index;
        while (index < text.size() && is_identifier_part(text[index])) {
            index++;
        }

        if (start > 0 && text[start - 1] == '.') {
            continue;
        }

        std::size_t look_ahead = index;
        while (look_ahead < text.size() && std::isspace(static_cast<unsigned char>(text[look_ahead]))) {
            look_ahead++;
        }
        if (look_ahead < text.size() && text[look_ahead] == '(') {
            continue;
        }

        identifiers.push_back(text.substr(start, index - start));
    }
    return identifiers;
}

SymbolInfo* find_symbol(std::vector<Scope>& scopes, const std::string& name) {
    for (std::vector<Scope>::reverse_iterator it = scopes.rbegin(); it != scopes.rend(); ++it) {
        Scope::iterator found = it->find(name);
        if (found != it->end()) {
            return &found->second;
        }
    }
    return 0;
}

void inspect_expression(const std::string& expr, int line_no, std::vector<Scope>& scopes, std::vector<pycompiler::CompilerError>& errors, std::set<std::string>& seen) {
    const std::string trimmed = trim(expr);
    if (trimmed.empty()) {
        return;
    }

    if (std::regex_search(trimmed, std::regex(R"((/|//|%)\s*0+\b)"))) {
        add_error(errors, seen, line_no, 0, "Possible division by zero detected.");
    }

    const std::string cleaned = scrub_literals(trimmed);
    const std::vector<std::string> identifiers = extract_identifiers(cleaned);
    for (std::vector<std::string>::const_iterator it = identifiers.begin(); it != identifiers.end(); ++it) {
        const std::string& name = *it;
        if (PYTHON_KEYWORDS.count(name) || PYTHON_BUILTINS.count(name)) {
            continue;
        }

        SymbolInfo* symbol = find_symbol(scopes, name);
        if (symbol == 0) {
            add_error(errors, seen, line_no, 0, "Undeclared identifier '" + name + "'.");
        } else if (!symbol->initialized) {
            add_error(errors, seen, line_no, 0, "Variable '" + name + "' is used without initialization.");
        }
    }
}

std::vector<std::string> parse_parameters(const std::string& text) {
    std::vector<std::string> params;
    std::stringstream stream(text);
    std::string part;
    while (std::getline(stream, part, ',')) {
        std::string current = trim(part);
        if (current.empty()) {
            continue;
        }
        std::size_t assign_pos = current.find('=');
        if (assign_pos != std::string::npos) {
            current = trim(current.substr(0, assign_pos));
        }
        std::size_t colon_pos = current.find(':');
        if (colon_pos != std::string::npos) {
            current = trim(current.substr(0, colon_pos));
        }
        if (!current.empty() && current[0] == '*') {
            current.erase(0, current.find_first_not_of('*'));
        }
        if (!current.empty()) {
            params.push_back(current);
        }
    }
    return params;
}
}

namespace pycompiler {

SemanticResult analyze_semantics(const std::string& source) {
    SemanticResult result;
    std::set<std::string> seen;
    std::vector<Scope> scopes(1);
    std::vector<int> indent_levels(1, 0);
    PendingScope pending_scope = {-1, std::vector<std::string>()};

    const std::vector<std::string> lines = split_lines(source);
    static const std::regex assignment_pattern(R"(^\s*([A-Za-z_]\w*)\s*=\s*(.+)$)");
    static const std::regex augmented_assignment_pattern(R"(^\s*([A-Za-z_]\w*)\s*(\+=|-=|\*=|/=|//=|%=|\*\*=)\s*(.+)$)");
    static const std::regex function_pattern(R"(^\s*def\s+([A-Za-z_]\w*)\s*\((.*)\)\s*:\s*$)");
    static const std::regex class_pattern(R"(^\s*class\s+([A-Za-z_]\w*)[^:]*:\s*$)");
    static const std::regex for_pattern(R"(^\s*for\s+([A-Za-z_]\w*)\s+in\s+(.+)\s*:\s*$)");

    for (std::size_t index = 0; index < lines.size(); ++index) {
        const std::string& raw_line = lines[index];
        const std::string stripped = trim(raw_line);
        if (stripped.empty() || starts_with(stripped, "#")) {
            continue;
        }

        const int line_no = static_cast<int>(index + 1);
        const int indent = count_indent_columns(raw_line);

        while (indent < indent_levels.back() && scopes.size() > 1) {
            scopes.pop_back();
            indent_levels.pop_back();
        }

        if (pending_scope.parent_indent >= 0) {
            if (indent > pending_scope.parent_indent) {
                scopes.push_back(Scope());
                indent_levels.push_back(indent);
                for (std::vector<std::string>::const_iterator it = pending_scope.initialized_names.begin(); it != pending_scope.initialized_names.end(); ++it) {
                    scopes.back()[*it] = {true};
                }
            }
            pending_scope.parent_indent = -1;
            pending_scope.initialized_names.clear();
        } else if (indent > indent_levels.back()) {
            scopes.push_back(Scope());
            indent_levels.push_back(indent);
        }

        std::smatch match;
        if (std::regex_match(raw_line, match, function_pattern)) {
            const std::string name = match[1].str();
            scopes.back()[name] = {true};
            pending_scope.parent_indent = indent;
            pending_scope.initialized_names = parse_parameters(match[2].str());
            continue;
        }

        if (std::regex_match(raw_line, match, class_pattern)) {
            scopes.back()[match[1].str()] = {true};
            pending_scope.parent_indent = indent;
            pending_scope.initialized_names.clear();
            continue;
        }

        if (std::regex_match(raw_line, match, for_pattern)) {
            const std::string loop_name = match[1].str();
            inspect_expression(match[2].str(), line_no, scopes, result.errors, seen);
            scopes.back()[loop_name] = {true};
            pending_scope.parent_indent = indent;
            pending_scope.initialized_names.clear();
            continue;
        }

        if (std::regex_match(raw_line, match, assignment_pattern)) {
            const std::string name = match[1].str();
            const std::string expr = match[2].str();
            inspect_expression(expr, line_no, scopes, result.errors, seen);
            scopes.back()[name] = {true};
            continue;
        }

        if (std::regex_match(raw_line, match, augmented_assignment_pattern)) {
            const std::string name = match[1].str();
            SymbolInfo* symbol = find_symbol(scopes, name);
            if (symbol == 0) {
                add_error(result.errors, seen, line_no, 0, "Undeclared identifier '" + name + "'.");
            } else if (!symbol->initialized) {
                add_error(result.errors, seen, line_no, 0, "Variable '" + name + "' is used without initialization.");
            }
            inspect_expression(match[3].str(), line_no, scopes, result.errors, seen);
            scopes.back()[name] = {true};
            continue;
        }

        if (starts_with(stripped, "if ") || starts_with(stripped, "elif ") || starts_with(stripped, "while ") || starts_with(stripped, "return ") || starts_with(stripped, "assert ")) {
            std::size_t marker = stripped.find(' ');
            inspect_expression(stripped.substr(marker + 1), line_no, scopes, result.errors, seen);
            continue;
        }

        if (starts_with(stripped, "from ")) {
            continue;
        }

        if (starts_with(stripped, "import ")) {
            std::stringstream stream(stripped.substr(7));
            std::string module_name;
            while (std::getline(stream, module_name, ',')) {
                const std::string clean_name = trim(module_name);
                if (!clean_name.empty()) {
                    const std::size_t alias_pos = clean_name.find(" as ");
                    const std::string binding = alias_pos == std::string::npos ? clean_name : trim(clean_name.substr(alias_pos + 4));
                    const std::size_t dot_pos = binding.find('.');
                    scopes.back()[dot_pos == std::string::npos ? binding : binding.substr(0, dot_pos)] = {true};
                }
            }
            continue;
        }

        inspect_expression(raw_line, line_no, scopes, result.errors, seen);
    }

    return result;
}

}  // namespace pycompiler
