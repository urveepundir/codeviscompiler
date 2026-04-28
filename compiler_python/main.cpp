#include <iostream>
#include <iterator>
#include <string>
#include <vector>

#include "include/lexer.h"
#include "include/parser.h"
#include "include/semantic.h"
#include "include/token.h"

namespace {
std::string escape_json(const std::string& value) {
    std::string escaped;
    escaped.reserve(value.size());

    for (std::size_t index = 0; index < value.size(); ++index) {
        unsigned char ch = static_cast<unsigned char>(value[index]);
        switch (ch) {
            case '\\':
                escaped += "\\\\";
                break;
            case '"':
                escaped += "\\\"";
                break;
            case '\n':
                escaped += "\\n";
                break;
            case '\r':
                escaped += "\\r";
                break;
            case '\t':
                escaped += "\\t";
                break;
            default:
                escaped.push_back(static_cast<char>(ch));
                break;
        }
    }

    return escaped;
}

void print_error_list(const std::vector<pycompiler::CompilerError>& errors, const std::string& name) {
    std::cout << "  \"" << name << "\": [\n";
    for (std::size_t index = 0; index < errors.size(); ++index) {
        const pycompiler::CompilerError& error = errors[index];
        std::cout << "    {\"line\":" << error.line
                  << ",\"message\":\"" << escape_json(error.message) << "\"";
        if (error.column > 0) {
            std::cout << ",\"col\":" << error.column;
        }
        std::cout << "}";
        if (index + 1 < errors.size()) {
            std::cout << ",";
        }
        std::cout << "\n";
    }
    std::cout << "  ]";
}
}

int main() {
    std::string source(
        std::istreambuf_iterator<char>(std::cin),
        std::istreambuf_iterator<char>()
    );

    pycompiler::LexerResult lexer = pycompiler::tokenize_python(source);
    pycompiler::ParserResult parser = pycompiler::analyze_syntax(source, lexer.tokens);
    pycompiler::SemanticResult semantic = pycompiler::analyze_semantics(source);

    std::cout << "{\n";

    std::cout << "  \"tokens\": [\n";
    for (std::size_t index = 0; index < lexer.tokens.size(); ++index) {
        const pycompiler::Token& token = lexer.tokens[index];
        if (token.type == pycompiler::TOKEN_EOF) {
            continue;
        }

        std::cout << "    {\"type\":\"" << escape_json(pycompiler::token_type_to_string(token.type))
                  << "\",\"value\":\"" << escape_json(token.value)
                  << "\",\"line\":" << token.line
                  << ",\"col\":" << token.column << "}";

        bool has_more_visible = false;
        for (std::size_t next = index + 1; next < lexer.tokens.size(); ++next) {
            if (lexer.tokens[next].type != pycompiler::TOKEN_EOF) {
                has_more_visible = true;
                break;
            }
        }
        if (has_more_visible) {
            std::cout << ",";
        }
        std::cout << "\n";
    }
    std::cout << "  ],\n";

    print_error_list(lexer.errors, "lex_errors");
    std::cout << ",\n";
    print_error_list(parser.errors, "syntax_errors");
    std::cout << ",\n";
    print_error_list(semantic.errors, "semantic_errors");
    std::cout << ",\n";
    std::cout << "  \"ast\": \"" << escape_json(parser.ast_status) << "\"\n";
    std::cout << "}\n";

    return 0;
}
