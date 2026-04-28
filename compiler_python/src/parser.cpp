#include "../include/parser.h"

#include <algorithm>
#include <cctype>
#include <regex>
#include <set>
#include <sstream>
#include <stack>
#include <string>
#include <vector>

namespace {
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

bool line_requires_colon(const std::string& stripped) {
    static const std::regex pattern(
        R"(^(if|elif|else|for|while|def|class|try|except|finally|with)\b)"
    );
    return std::regex_search(stripped, pattern);
}

bool ends_with_colon(const std::string& stripped) {
    return !stripped.empty() && stripped[stripped.size() - 1] == ':';
}

bool ends_with_operator(const std::string& stripped) {
    static const std::regex pattern(R"((==|!=|<=|>=|\+=|-=|\*=|/=|%=|//=|\*\*=|=|\+|-|\*|/|%|,|\(|\[|\{)\s*$)");
    return std::regex_search(stripped, pattern);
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
}

namespace pycompiler {

ParserResult analyze_syntax(const std::string& source, const std::vector<Token>& tokens) {
    ParserResult result;
    result.ast_status = "Python analysis complete";
    std::set<std::string> seen;

    std::stack<Token> delimiter_stack;
    for (std::vector<Token>::const_iterator it = tokens.begin(); it != tokens.end(); ++it) {
        if (it->type != TOKEN_DELIMITER) {
            continue;
        }

        if (it->value == "(" || it->value == "[" || it->value == "{") {
            delimiter_stack.push(*it);
            continue;
        }

        if (it->value == ")" || it->value == "]" || it->value == "}") {
            char expected = it->value == ")" ? '(' : (it->value == "]" ? '[' : '{');
            if (delimiter_stack.empty() || delimiter_stack.top().value[0] != expected) {
                add_error(result.errors, seen, it->line, it->column, std::string("Unexpected '") + it->value + "'.");
            } else {
                delimiter_stack.pop();
            }
        }
    }

    while (!delimiter_stack.empty()) {
        Token token = delimiter_stack.top();
        delimiter_stack.pop();
        char expected = token.value == "(" ? ')' : (token.value == "[" ? ']' : '}');
        add_error(result.errors, seen, token.line, token.column, std::string("Expected '") + expected + "' to close '" + token.value + "'.");
    }

    const std::vector<std::string> lines = split_lines(source);
    bool expecting_block = false;
    int parent_indent = 0;

    for (std::size_t index = 0; index < lines.size(); ++index) {
        const std::string stripped = trim(lines[index]);
        if (stripped.empty() || starts_with(stripped, "#")) {
            continue;
        }

        const int line_no = static_cast<int>(index + 1);
        const int indent = count_indent_columns(lines[index]);

        if (expecting_block) {
            if (indent <= parent_indent) {
                add_error(result.errors, seen, line_no, 1, "Expected an indented block.");
            }
            expecting_block = false;
        }

        if (line_requires_colon(stripped) && !ends_with_colon(stripped)) {
            add_error(result.errors, seen, line_no, 0, "Missing ':' at the end of the block statement.");
        }

        if (ends_with_operator(stripped) && !ends_with_colon(stripped) && stripped[stripped.size() - 1] != '\\') {
            add_error(result.errors, seen, line_no, 0, "Incomplete expression at the end of the line.");
        }

        if (ends_with_colon(stripped) && line_requires_colon(stripped)) {
            expecting_block = true;
            parent_indent = indent;
        }
    }

    return result;
}

}  // namespace pycompiler
