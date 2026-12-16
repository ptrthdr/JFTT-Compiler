#include "codegen.hpp"

#include <cstdint>
#include <sstream>

namespace jftt {
namespace {

void load_number(std::ostream& code, std::int64_t value) {
    code << "RST\n";
    if (value == 0) {
        return;
    }

    // Arytmetyka bez znaku pozwala wyznaczyć moduł także dla -2^63.
    const auto bits = static_cast<std::uint64_t>(value);
    const auto magnitude = value < 0 ? std::uint64_t{0} - bits : bits;
    std::uint64_t bit = 1;
    while (bit <= magnitude / 2) {
        bit <<= 1;
    }
    const char* step = value < 0 ? "DEC\n" : "INC\n";
    for (; bit != 0; bit >>= 1) {
        if ((magnitude & bit) != 0) {
            code << step;
        }
        if (bit != 1) {
            code << "SHL\n";
        }
    }
}

} // namespace

std::string generate_code(const std::vector<ResolvedIoCommand>& commands) {
    std::ostringstream code;
    for (const auto& command : commands) {
        if (command.kind == CommandKind::Read) {
            code << "READ\nSTORE " << std::get<std::size_t>(command.operand) << '\n';
            continue;
        }

        if (const auto* number = std::get_if<std::int64_t>(&command.operand)) {
            load_number(code, *number);
        } else {
            code << "LOAD " << std::get<std::size_t>(command.operand) << '\n';
        }
        code << "WRITE\n";
    }
    code << "HALT\n";
    return code.str();
}

} // namespace jftt
