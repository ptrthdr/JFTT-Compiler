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

class CodeGenerator {
public:
    std::string generate(const std::vector<ResolvedCommand>& commands) {
        for (const auto& command : commands) {
            if (const auto* io = std::get_if<ResolvedIoCommand>(&command)) {
                if (io->kind == CommandKind::Read) {
                    read(std::get<std::size_t>(io->operand));
                } else {
                    write(io->operand);
                }
            } else {
                assign(std::get<ResolvedAssignment>(command));
            }
        }
        code_ << "HALT\n";
        return code_.str();
    }

private:
    std::ostringstream code_;

    // Zmienne zajmują komórki od 1, więc pod adresem 0 można zapisać stałą.
    static constexpr std::size_t scratch = 0;

    void read(std::size_t address) {
        code_ << "READ\nSTORE " << address << '\n';
    }

    void write(const ResolvedOperand& operand) {
        load(operand);
        code_ << "WRITE\n";
    }

    void assign(const ResolvedAssignment& assignment) {
        evaluate(assignment.expression);
        code_ << "STORE " << assignment.destination << '\n';
    }

    void load(const ResolvedOperand& operand) {
        if (const auto* number = std::get_if<std::int64_t>(&operand)) {
            load_number(code_, *number);
        } else {
            code_ << "LOAD " << std::get<std::size_t>(operand) << '\n';
        }
    }

    void evaluate(const ResolvedExpression& expression) {
        if (!expression.tail) {
            load(expression.left);
            return;
        }

        const auto& tail = *expression.tail;
        std::size_t address = scratch;
        if (const auto* variable = std::get_if<std::size_t>(&tail.right)) {
            address = *variable;
        } else {
            load(tail.right);
            code_ << "STORE " << scratch << '\n';
        }
        load(expression.left);
        code_ << (tail.operation == Operator::Add ? "ADD " : "SUB ") << address << '\n';
    }
};

} // namespace

std::string generate_code(const std::vector<ResolvedCommand>& commands) {
    return CodeGenerator{}.generate(commands);
}

} // namespace jftt
