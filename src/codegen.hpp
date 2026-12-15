#ifndef JFTT_CODEGEN_HPP
#define JFTT_CODEGEN_HPP

#include "parser.hpp"

namespace jftt {

class CodegenError : public std::runtime_error {
public:
    CodegenError(SourceLocation location, const std::string& message)
        : std::runtime_error(message), location(location) {}

    SourceLocation location;
};

std::string generate_code(const Program& program);

} // namespace jftt

#endif
