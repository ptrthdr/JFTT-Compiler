#include "codegen.hpp"

#include "assembly.hpp"

#include <cstdint>

namespace jftt {
namespace {

void load_number(Assembly& code, std::int64_t value) {
    code.emit("RST");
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
    const char* step = value < 0 ? "DEC" : "INC";
    for (; bit != 0; bit >>= 1) {
        if ((magnitude & bit) != 0) {
            code.emit(step);
        }
        if (bit != 1) {
            code.emit("SHL");
        }
    }
}

class CodeGenerator {
public:
    std::string generate(const std::vector<ResolvedCommand>& commands) {
        block(commands);
        code_.emit("HALT");
        return code_.finish();
    }

private:
    Assembly code_;

    // Zmienne zajmują komórki od 1, więc pod adresem 0 można zapisać stałą.
    static constexpr std::size_t scratch = 0;

    void block(const std::vector<ResolvedCommand>& commands) {
        for (const auto& command : commands) {
            if (const auto* io = std::get_if<ResolvedIoCommand>(&command)) {
                if (io->kind == CommandKind::Read) {
                    read(std::get<std::size_t>(io->operand));
                } else {
                    write(io->operand);
                }
            } else if (const auto* assignment = std::get_if<ResolvedAssignment>(&command)) {
                assign(*assignment);
            } else if (const auto* conditional = std::get_if<std::unique_ptr<ResolvedIf>>(&command)) {
                branch(**conditional);
            } else if (const auto* repeated = std::get_if<std::unique_ptr<ResolvedLoop>>(&command)) {
                loop(**repeated);
            } else {
                for_loop(*std::get<std::unique_ptr<ResolvedFor>>(command));
            }
        }
    }

    void read(std::size_t address) {
        code_.emit("READ");
        code_.emit("STORE", address);
    }

    void write(const ResolvedOperand& operand) {
        load(operand);
        code_.emit("WRITE");
    }

    void assign(const ResolvedAssignment& assignment) {
        evaluate(assignment.expression);
        code_.emit("STORE", assignment.destination);
    }

    void load(const ResolvedOperand& operand) {
        if (const auto* number = std::get_if<std::int64_t>(&operand)) {
            load_number(code_, *number);
        } else {
            code_.emit("LOAD", std::get<std::size_t>(operand));
        }
    }

    void evaluate(const ResolvedExpression& expression) {
        if (!expression.tail) {
            load(expression.left);
            return;
        }

        const auto& tail = *expression.tail;
        calculate(tail.operation == Operator::Add ? "ADD" : "SUB",
                  expression.left, tail.right);
    }

    void calculate(std::string_view opcode, const ResolvedOperand& left,
                   const ResolvedOperand& right) {
        std::size_t address = scratch;
        if (const auto* variable = std::get_if<std::size_t>(&right)) {
            address = *variable;
        } else {
            load(right);
            code_.emit("STORE", scratch);
        }
        load(left);
        code_.emit(opcode, address);
    }

    void jump_if_false(const ResolvedCondition& condition, Assembly::Label target) {
        // Znak różnicy określa relację między lewą i prawą stroną.
        calculate("SUB", condition.left, condition.right);
        switch (condition.comparison) {
        case Comparison::Equal:
            code_.jump("JNEG", target);
            code_.jump("JPOS", target);
            break;
        case Comparison::NotEqual:
            code_.jump("JZERO", target);
            break;
        case Comparison::Less:
            code_.jump("JZERO", target);
            code_.jump("JPOS", target);
            break;
        case Comparison::LessEqual:
            code_.jump("JPOS", target);
            break;
        case Comparison::Greater:
            code_.jump("JZERO", target);
            code_.jump("JNEG", target);
            break;
        case Comparison::GreaterEqual:
            code_.jump("JNEG", target);
            break;
        }
    }

    void branch(const ResolvedIf& command) {
        const auto otherwise = code_.label();
        jump_if_false(command.condition, otherwise);
        block(command.then_branch);
        if (command.else_branch.empty()) {
            code_.mark(otherwise);
            return;
        }

        const auto end = code_.label();
        code_.jump("JUMP", end);
        code_.mark(otherwise);
        block(command.else_branch);
        code_.mark(end);
    }

    void loop(const ResolvedLoop& command) {
        const auto start = code_.label();
        code_.mark(start);
        if (command.kind == LoopKind::Repeat) {
            block(command.body);
            jump_if_false(command.condition, start);
            return;
        }

        const auto end = code_.label();
        jump_if_false(command.condition, end);
        block(command.body);
        code_.jump("JUMP", start);
        code_.mark(end);
    }

    void for_loop(const ResolvedFor& command) {
        load(command.first);
        code_.emit("STORE", command.iterator);
        load(command.last);
        code_.emit("STORE", command.bound);

        const auto start = code_.label();
        const auto end = code_.label();
        const bool ascending = command.direction == Direction::Up;
        code_.mark(start);
        code_.emit("LOAD", command.iterator);
        code_.emit("SUB", command.bound);
        code_.jump(ascending ? "JPOS" : "JNEG", end);

        block(command.body);
        code_.emit("LOAD", command.iterator);
        code_.emit(ascending ? "INC" : "DEC");
        code_.emit("STORE", command.iterator);
        code_.jump("JUMP", start);
        code_.mark(end);
    }
};

} // namespace

std::string generate_code(const std::vector<ResolvedCommand>& commands) {
    return CodeGenerator{}.generate(commands);
}

} // namespace jftt
