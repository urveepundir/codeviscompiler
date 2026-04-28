#ifndef PYTHON_TOKEN_H
#define PYTHON_TOKEN_H

#include <string>

namespace pycompiler {

enum TokenType {
    TOKEN_KEYWORD,
    TOKEN_IDENTIFIER,
    TOKEN_NUMBER_LITERAL,
    TOKEN_STRING_LITERAL,
    TOKEN_OPERATOR,
    TOKEN_DELIMITER,
    TOKEN_INDENT,
    TOKEN_DEDENT,
    TOKEN_NEWLINE,
    TOKEN_EOF
};

struct Token {
    TokenType type;
    std::string value;
    int line;
    int column;
};

struct CompilerError {
    int line;
    int column;
    std::string message;
};

const char* token_type_to_string(TokenType type);

}  // namespace pycompiler

#endif
