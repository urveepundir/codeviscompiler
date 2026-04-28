#include "../include/parser.h"

#include <string.h>

static int is_type_token(TokenType type) {
    return type == TOKEN_INT || type == TOKEN_FLOAT || type == TOKEN_CHAR || type == TOKEN_VOID;
}

static int is_statement_starter(TokenType type) {
    return is_type_token(type) || type == TOKEN_IDENTIFIER || type == TOKEN_IF || type == TOKEN_RETURN || type == TOKEN_LBRACE;
}

void run_ll1_parser(Parser* parser) {
    int saw_function_header = 0;

    for (int i = 0; i < parser->token_count; i++) {
        Token* token = parser->tokens[i];
        Token* next = i + 1 < parser->token_count ? parser->tokens[i + 1] : NULL;
        Token* next2 = i + 2 < parser->token_count ? parser->tokens[i + 2] : NULL;
        Token* next3 = i + 3 < parser->token_count ? parser->tokens[i + 3] : NULL;

        if (!token) {
            continue;
        }

        if (is_type_token(token->type) && next && next->type == TOKEN_IDENTIFIER && next2 && next2->type == TOKEN_LPAREN) {
            saw_function_header = 1;
        }

        if ((token->type == TOKEN_IF || token->type == TOKEN_WHILE || token->type == TOKEN_FOR) &&
            (!next || next->type != TOKEN_LPAREN)) {
            add_parser_error(parser, "LL(1): expected '(' after control keyword", token->line, token->column);
        }

        if (token->type == TOKEN_RETURN && next && next->type == TOKEN_SEMICOLON) {
            continue;
        }

        if (is_statement_starter(token->type) &&
            next && next->type == TOKEN_RBRACE &&
            token->type != TOKEN_LBRACE) {
            add_parser_error(parser, "LL(1): expected statement terminator before '}'", token->line, token->column);
        }

        if (token->type == TOKEN_IDENTIFIER &&
            next && next->type == TOKEN_ASSIGN &&
            next2 && next2->type == TOKEN_SEMICOLON) {
            add_parser_error(parser, "LL(1): assignment needs an expression on the right side", token->line, token->column);
        }

        if (token->type == TOKEN_IF &&
            next && next->type == TOKEN_LPAREN &&
            next2 && next2->type == TOKEN_RPAREN) {
            add_parser_error(parser, "LL(1): empty condition is not allowed", token->line, token->column);
        }

        if (token->type == TOKEN_IDENTIFIER &&
            next && next->type == TOKEN_LPAREN &&
            next2 && next2->type == TOKEN_RPAREN &&
            next3 && next3->type != TOKEN_SEMICOLON && next3->type != TOKEN_LBRACE) {
            add_parser_error(parser, "LL(1): expected ';' after function call", token->line, token->column);
        }
    }

    if (!saw_function_header && parser->token_count > 0 && parser->tokens[0]) {
        add_parser_error(parser, "LL(1): expected a function definition at the top level", parser->tokens[0]->line, parser->tokens[0]->column);
    }
}
