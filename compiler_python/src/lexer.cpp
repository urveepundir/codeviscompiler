#include "../include/lexer.h"

#include <cctype>
#include <sstream>
#include <string>
#include <unordered_set>
#include <vector>

namespace {
const std::unordered_set<std::string> PYTHON_KEYWORDS = {
    "False", "None", "True", "and", "as", "assert", "async", "await", "break",
    "class", "continue", "def", "del", "elif", "else", "except", "finally",
    "for", "from", "global", "if", "import", "in", "is", "lambda", "nonlocal",
    "not", "or", "pass", "raise", "return", "try", "while", "with", "yield"
};

const std::vector<std::string> MULTI_CHAR_OPERATORS = {
    "**=", "//=", "==", "!=", "<=", ">=", "+=", "-=", "*=", "/=", "%=", "**",
    "//", "->", ":="
};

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

int count_indent_columns(const std::string& line, std::size_t* content_index) {
    int columns = 0;
    std::size_t index = 0;
    while (index < line.size()) {
        if (line[index] == ' ') {
            columns++;
        } else if (line[index] == '\t') {
            columns += 4;
        } else {
            break;
        }
        index++;
    }
    if (content_index) {
        *content_index = index;
    }
    return columns;
}

bool is_identifier_start(char ch) {
    return std::isalpha(static_cast<unsigned char>(ch)) || ch == '_';
}

bool is_identifier_part(char ch) {
    return std::isalnum(static_cast<unsigned char>(ch)) || ch == '_';
}

bool is_delimiter(char ch) {
    const std::string delimiters = "(){}[],.";
    return delimiters.find(ch) != std::string::npos;
}

bool is_single_char_operator(char ch) {
    const std::string operators = "=+-*/%<>!&|^~:@";
    return operators.find(ch) != std::string::npos;
}

void add_token(std::vector<pycompiler::Token>& tokens, pycompiler::TokenType type, const std::string& value, int line, int column) {
    tokens.push_back({type, value, line, column});
}

void add_error(std::vector<pycompiler::CompilerError>& errors, int line, int column, const std::string& message) {
    errors.push_back({line, column, message});
}
}

namespace pycompiler {

LexerResult tokenize_python(const std::string& source) {
    LexerResult result;
    const std::vector<std::string> lines = split_lines(source);
    std::vector<int> indent_stack(1, 0);

    for (std::size_t line_index = 0; line_index < lines.size(); ++line_index) {
        const std::string& raw_line = lines[line_index];
        std::size_t content_index = 0;
        const int indent_columns = count_indent_columns(raw_line, &content_index);
        const std::string body = raw_line.substr(content_index);
        const std::string stripped = trim(body);
        const int line_no = static_cast<int>(line_index + 1);

        if (stripped.empty() || stripped[0] == '#') {
            continue;
        }

        if (indent_columns > indent_stack.back()) {
            indent_stack.push_back(indent_columns);
            add_token(result.tokens, TOKEN_INDENT, "<INDENT>", line_no, 1);
        } else if (indent_columns < indent_stack.back()) {
            while (indent_stack.size() > 1 && indent_columns < indent_stack.back()) {
                indent_stack.pop_back();
                add_token(result.tokens, TOKEN_DEDENT, "<DEDENT>", line_no, 1);
            }
            if (indent_columns != indent_stack.back()) {
                add_error(result.errors, line_no, 1, "Inconsistent indentation level.");
            }
        }

        std::size_t index = content_index;
        int column = indent_columns + 1;

        while (index < raw_line.size()) {
            char ch = raw_line[index];
            if (std::isspace(static_cast<unsigned char>(ch))) {
                index++;
                column++;
                continue;
            }

            if (ch == '#') {
                break;
            }

            if (ch == '"' || ch == '\'') {
                const char quote = ch;
                const int start_column = column;
                std::string value(1, ch);
                index++;
                column++;
                bool escaped = false;
                bool closed = false;

                while (index < raw_line.size()) {
                    char current = raw_line[index];
                    value.push_back(current);
                    index++;
                    column++;

                    if (escaped) {
                        escaped = false;
                        continue;
                    }
                    if (current == '\\') {
                        escaped = true;
                        continue;
                    }
                    if (current == quote) {
                        closed = true;
                        break;
                    }
                }

                if (closed) {
                    add_token(result.tokens, TOKEN_STRING_LITERAL, value, line_no, start_column);
                } else {
                    add_error(result.errors, line_no, start_column, "Unterminated string literal.");
                }
                continue;
            }

            if (is_identifier_start(ch)) {
                const int start_column = column;
                const std::size_t start = index;
                while (index < raw_line.size() && is_identifier_part(raw_line[index])) {
                    index++;
                    column++;
                }
                const std::string value = raw_line.substr(start, index - start);
                add_token(
                    result.tokens,
                    PYTHON_KEYWORDS.count(value) ? TOKEN_KEYWORD : TOKEN_IDENTIFIER,
                    value,
                    line_no,
                    start_column
                );
                continue;
            }

            if (std::isdigit(static_cast<unsigned char>(ch))) {
                const int start_column = column;
                const std::size_t start = index;
                bool has_dot = false;
                while (index < raw_line.size()) {
                    char current = raw_line[index];
                    if (std::isdigit(static_cast<unsigned char>(current))) {
                        index++;
                        column++;
                        continue;
                    }
                    if (current == '.' && !has_dot) {
                        has_dot = true;
                        index++;
                        column++;
                        continue;
                    }
                    break;
                }
                add_token(result.tokens, TOKEN_NUMBER_LITERAL, raw_line.substr(start, index - start), line_no, start_column);
                continue;
            }

            bool matched_operator = false;
            for (std::vector<std::string>::const_iterator it = MULTI_CHAR_OPERATORS.begin(); it != MULTI_CHAR_OPERATORS.end(); ++it) {
                const std::string& op = *it;
                if (raw_line.compare(index, op.size(), op) == 0) {
                    add_token(result.tokens, TOKEN_OPERATOR, op, line_no, column);
                    index += op.size();
                    column += static_cast<int>(op.size());
                    matched_operator = true;
                    break;
                }
            }
            if (matched_operator) {
                continue;
            }

            if (is_single_char_operator(ch)) {
                add_token(result.tokens, TOKEN_OPERATOR, std::string(1, ch), line_no, column);
                index++;
                column++;
                continue;
            }

            if (is_delimiter(ch)) {
                add_token(result.tokens, TOKEN_DELIMITER, std::string(1, ch), line_no, column);
                index++;
                column++;
                continue;
            }

            add_error(result.errors, line_no, column, std::string("Unexpected character '") + ch + "'.");
            index++;
            column++;
        }

        add_token(result.tokens, TOKEN_NEWLINE, "\\n", line_no, static_cast<int>(raw_line.size()) + 1);
    }

    while (indent_stack.size() > 1) {
        indent_stack.pop_back();
        add_token(result.tokens, TOKEN_DEDENT, "<DEDENT>", static_cast<int>(lines.size()), 1);
    }

    add_token(result.tokens, TOKEN_EOF, "", static_cast<int>(lines.size() + 1), 1);
    return result;
}

}  // namespace pycompiler
