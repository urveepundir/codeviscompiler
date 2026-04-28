#ifndef PARSER_PASSES_H
#define PARSER_PASSES_H

#include "parser.h"

typedef struct {
    const char* name;
    const char* role;
} SyntaxParserInfo;

int get_available_syntax_parser_count(void);
const SyntaxParserInfo* get_available_syntax_parser_info(int index);
const SyntaxParserInfo* get_selected_syntax_parser_info(ParserMode mode);

#endif
