#include "../include/parser_passes.h"

#include <stdio.h>
#include <string.h>

static int parser_error_contains(Parser* parser, int line, const char* message_fragment) {
    char line_text[32];
    snprintf(line_text, sizeof(line_text), "\"line\":%d", line);

    for (int index = 0; index < parser->error_count; index++) {
        if (parser->errors[index] &&
            strstr(parser->errors[index], line_text) &&
            strstr(parser->errors[index], message_fragment)) {
            return 1;
        }
    }
    return 0;
}

static int is_statement_start(TokenType type) {
    return type == TOKEN_INT || type == TOKEN_FLOAT || type == TOKEN_CHAR ||
           type == TOKEN_IDENTIFIER || type == TOKEN_RETURN;
}

void run_statement_pattern_pass(Parser* parser) {
    for (int index = 0; index < parser->token_count; index++) {
        Token* token = parser->tokens[index];
        Token* next = index + 1 < parser->token_count ? parser->tokens[index + 1] : NULL;

        if (!token || !next) {
            continue;
        }

        if ((token->type == TOKEN_IF || token->type == TOKEN_WHILE || token->type == TOKEN_FOR) &&
            next->type != TOKEN_LPAREN &&
            !parser_error_contains(parser, token->line, "Expected '(' after control statement")) {
            add_parser_error(parser, "Expected '(' after control statement", token->line, token->column);
        }

        if (is_statement_start(token->type) &&
            next->type == TOKEN_RBRACE &&
            !parser_error_contains(parser, token->line, "Statement may be missing ';'")) {
            add_parser_error(parser, "Statement may be missing ';'", token->line, token->column);
        }
    }
}
