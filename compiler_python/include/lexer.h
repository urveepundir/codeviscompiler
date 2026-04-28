#ifndef PYTHON_LEXER_H
#define PYTHON_LEXER_H

#include <string>
#include <vector>

#include "token.h"

namespace pycompiler {

struct LexerResult {
    std::vector<Token> tokens;
    std::vector<CompilerError> errors;
};

LexerResult tokenize_python(const std::string& source);

}  // namespace pycompiler

#endif
