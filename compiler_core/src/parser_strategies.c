#include "../include/parser_passes.h"

#include <stddef.h>

static const SyntaxParserInfo SYNTAX_PARSERS[] = {
    {"Recursive Descent", "Top-down parser that builds the main AST for the supported C subset."},
    {"LL(1)", "Predictive parser with one-token lookahead for a simplified grammar."},
    {"SLR", "Simple LR-style validator using shift/reduce-inspired structural checks."},
    {"CLR", "Canonical LR-style validator with stricter state-oriented syntax checks."}
};

int get_available_syntax_parser_count(void) {
    return (int)(sizeof(SYNTAX_PARSERS) / sizeof(SYNTAX_PARSERS[0]));
}

const SyntaxParserInfo* get_available_syntax_parser_info(int index) {
    if (index < 0 || index >= get_available_syntax_parser_count()) {
        return NULL;
    }
    return &SYNTAX_PARSERS[index];
}

const SyntaxParserInfo* get_selected_syntax_parser_info(ParserMode mode) {
    switch (mode) {
        case PARSER_MODE_LL1:
            return &SYNTAX_PARSERS[1];
        case PARSER_MODE_SLR:
            return &SYNTAX_PARSERS[2];
        case PARSER_MODE_CLR:
            return &SYNTAX_PARSERS[3];
        case PARSER_MODE_RECURSIVE_DESCENT:
        default:
            return &SYNTAX_PARSERS[0];
    }
}
