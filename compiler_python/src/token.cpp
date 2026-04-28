#include "../include/token.h"

namespace pycompiler {

const char* token_type_to_string(TokenType type) {
    switch (type) {
        case TOKEN_KEYWORD:
            return "KEYWORD";
        case TOKEN_IDENTIFIER:
            return "IDENTIFIER";
        case TOKEN_NUMBER_LITERAL:
            return "NUMBER_LITERAL";
        case TOKEN_STRING_LITERAL:
            return "STRING_LITERAL";
        case TOKEN_OPERATOR:
            return "OPERATOR";
        case TOKEN_DELIMITER:
            return "DELIMITER";
        case TOKEN_INDENT:
            return "INDENT";
        case TOKEN_DEDENT:
            return "DEDENT";
        case TOKEN_NEWLINE:
            return "NEWLINE";
        case TOKEN_EOF:
            return "EOF";
        default:
            return "UNKNOWN";
    }
}

}  // namespace pycompiler
