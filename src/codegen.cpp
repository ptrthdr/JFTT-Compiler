#include "codegen.hpp"

#include <charconv>
#include <cstdint>
#include <sstream>
#include <unordered_map>

namespace jftt {
namespace {

struct Variable {
    std::size_t address;
    bool initialized = false;
};

void load_number(std::ostream& code, const Token& number) {
    std::int64_t value = 0;
    const auto* end = number.text.data() + number.text.size();
    const auto result = std::from_chars(number.text.data(), end, value);
    if (result.ec != std::errc{} || result.ptr != end) {
        throw CodegenError(number.location, "Integer literal is outside the signed 64-bit range");
    }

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

std::string generate_code(const Program& program) {
    std::unordered_map<std::string, Variable> variables;
    for (const auto& declaration : program.declarations) {
        if (!variables.emplace(declaration.text, Variable{variables.size() + 1}).second) {
            throw CodegenError(declaration.location,
                               "Duplicate declaration of '" + declaration.text + "'");
        }
    }

    std::ostringstream code;
    for (const auto& command : program.commands) {
        const auto& operand = command.operand;
        if (command.kind == CommandKind::Write && operand.kind == TokenKind::Number) {
            load_number(code, operand);
            code << "WRITE\n";
            continue;
        }

        const auto found = variables.find(operand.text);
        if (found == variables.end()) {
            throw CodegenError(operand.location, "Undeclared variable '" + operand.text + "'");
        }
        auto& variable = found->second;
        if (command.kind == CommandKind::Read) {
            code << "READ\nSTORE " << variable.address << '\n';
            variable.initialized = true;
        } else {
            if (!variable.initialized) {
                throw CodegenError(operand.location,
                                   "Uninitialized variable '" + operand.text + "'");
            }
            code << "LOAD " << variable.address << "\nWRITE\n";
        }
    }
    code << "HALT\n";
    return code.str();
}

} // namespace jftt
