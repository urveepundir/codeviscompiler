#include "../include/parser.h"

#include <stddef.h>

static int is_open_token(TokenType type) {
    return type == TOKEN_LPAREN || type == TOKEN_LBRACE || type == TOKEN_LBRACKET;
}

static int is_close_token(TokenType type) {
    return type == TOKEN_RPAREN || type == TOKEN_RBRACE || type == TOKEN_RBRACKET;
}

static int matching_open(TokenType type) {
    return type == TOKEN_RPAREN ? TOKEN_LPAREN :
           (type == TOKEN_RBRACE ? TOKEN_LBRACE : TOKEN_LBRACKET);
}

void run_slr_parser(Parser* parser) {
    TokenType stack[512];
    int top = -1;

    for (int i = 0; i < parser->token_count; i++) {
        Token* token = parser->tokens[i];
        Token* next = i + 1 < parser->token_count ? parser->tokens[i + 1] : NULL;

        if (!token) {
            continue;
        }

        if (is_open_token(token->type)) {
            if (top < 511) {
                stack[++top] = token->type;
            }
            continue;
        }

        if (is_close_token(token->type)) {
            TokenType expected = matching_open(token->type);
            if (top < 0 || stack[top] != expected) {
                add_parser_error(parser, "SLR: reduce failed because delimiters do not match", token->line, token->column);
            } else {
                top--;
            }
        }

        if ((token->type == TOKEN_INT || token->type == TOKEN_FLOAT || token->type == TOKEN_CHAR) &&
            next && next->type == TOKEN_SEMICOLON) {
            add_parser_error(parser, "SLR: declaration is incomplete", token->line, token->column);
        }

        if (token->type == TOKEN_ASSIGN &&
            next && (next->type == TOKEN_SEMICOLON || next->type == TOKEN_RPAREN)) {
            add_parser_error(parser, "SLR: shift/reduce conflict around assignment expression", token->line, token->column);
        }
    }

    if (top >= 0 && parser->token_count > 0) {
        Token* token = parser->tokens[parser->token_count - 1];
        add_parser_error(parser, "SLR: input ended before all open constructs were reduced", token ? token->line : 0, token ? token->column : 0);
    }
}
