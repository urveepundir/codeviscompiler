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

void run_delimiter_balance_pass(Parser* parser) {
    Token* stack[512];
    int top = -1;

    for (int index = 0; index < parser->token_count; index++) {
        Token* token = parser->tokens[index];
        if (!token) {
            continue;
        }

        if (token->type == TOKEN_LPAREN || token->type == TOKEN_LBRACE || token->type == TOKEN_LBRACKET) {
            if (top < 511) {
                stack[++top] = token;
            }
            continue;
        }

        if (token->type == TOKEN_RPAREN || token->type == TOKEN_RBRACE || token->type == TOKEN_RBRACKET) {
            TokenType expected_type =
                token->type == TOKEN_RPAREN ? TOKEN_LPAREN :
                (token->type == TOKEN_RBRACE ? TOKEN_LBRACE : TOKEN_LBRACKET);

            if (top < 0 || stack[top]->type != expected_type) {
                if (!parser_error_contains(parser, token->line, "Unexpected closing delimiter")) {
                    add_parser_error(parser, "Unexpected closing delimiter", token->line, token->column);
                }
            } else {
                top--;
            }
        }
    }

    while (top >= 0) {
        Token* opener = stack[top--];
        if (!parser_error_contains(parser, opener->line, "Unclosed delimiter")) {
            add_parser_error(parser, "Unclosed delimiter", opener->line, opener->column);
        }
    }
}
