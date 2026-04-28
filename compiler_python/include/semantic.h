#ifndef PYTHON_SEMANTIC_H
#define PYTHON_SEMANTIC_H

#include <string>
#include <vector>

#include "token.h"

namespace pycompiler {

struct SemanticResult {
    std::vector<CompilerError> errors;
};

SemanticResult analyze_semantics(const std::string& source);

}  // namespace pycompiler

#endif
