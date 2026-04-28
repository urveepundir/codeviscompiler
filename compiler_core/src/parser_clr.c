#include "../include/parser.h"

#include <stddef.h>

static int can_follow_expression(TokenType type) {
    return type == TOKEN_SEMICOLON || type == TOKEN_RPAREN || type == TOKEN_COMMA || type == TOKEN_RBRACKET;
}

void run_clr_parser(Parser* parser) {
    int paren_depth = 0;
    int brace_depth = 0;

    for (int i = 0; i < parser->token_count; i++) {
        Token* token = parser->tokens[i];
        Token* next = i + 1 < parser->token_count ? parser->tokens[i + 1] : NULL;

        if (!token) {
            continue;
        }

        if (token->type == TOKEN_LPAREN) paren_depth++;
        if (token->type == TOKEN_RPAREN) paren_depth--;
        if (token->type == TOKEN_LBRACE) brace_depth++;
        if (token->type == TOKEN_RBRACE) brace_depth--;

        if (paren_depth < 0 || brace_depth < 0) {
            add_parser_error(parser, "CLR: parser entered an invalid LR state because of an unexpected closing symbol", token->line, token->column);
            paren_depth = paren_depth < 0 ? 0 : paren_depth;
            brace_depth = brace_depth < 0 ? 0 : brace_depth;
        }

        if ((token->type == TOKEN_PLUS || token->type == TOKEN_MINUS || token->type == TOKEN_MUL || token->type == TOKEN_DIV) &&
            next && can_follow_expression(next->type)) {
            add_parser_error(parser, "CLR: operator cannot be reduced without a right-hand operand", token->line, token->column);
        }

        if ((token->type == TOKEN_IF || token->type == TOKEN_WHILE) &&
            next && next->type != TOKEN_LPAREN) {
            add_parser_error(parser, "CLR: expected LR transition into condition state", token->line, token->column);
        }
    }

    if (paren_depth != 0 || brace_depth != 0) {
        Token* token = parser->token_count > 0 ? parser->tokens[parser->token_count - 1] : NULL;
        add_parser_error(parser, "CLR: parse ended before all parser states were closed", token ? token->line : 0, token ? token->column : 0);
    }
}
