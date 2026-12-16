#ifndef JFTT_CODEGEN_HPP
#define JFTT_CODEGEN_HPP

#include "semantics.hpp"

namespace jftt {

std::string generate_code(const std::vector<ResolvedIoCommand>& commands);

} // namespace jftt

#endif
