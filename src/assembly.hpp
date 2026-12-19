#ifndef JFTT_ASSEMBLY_HPP
#define JFTT_ASSEMBLY_HPP

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace jftt {

class Assembly {
public:
    using Label = std::size_t;

    void emit(std::string_view opcode) {
        lines_.emplace_back(opcode);
    }

    void emit(std::string_view opcode, std::size_t operand) {
        lines_.push_back(std::string(opcode) + ' ' + std::to_string(operand));
    }

    Label label() {
        labels_.emplace_back();
        return labels_.size() - 1;
    }

    void mark(Label label) {
        labels_.at(label) = lines_.size();
    }

    void jump(std::string_view opcode, Label target) {
        jumps_.push_back({lines_.size(), target});
        emit(opcode);
    }

    std::string finish() {
        for (const auto& jump : jumps_) {
            lines_[jump.line] += ' ';
            lines_[jump.line] += std::to_string(labels_.at(jump.target).value());
        }

        std::string result;
        for (const auto& line : lines_) {
            result += line;
            result += '\n';
        }
        return result;
    }

private:
    struct Jump {
        std::size_t line;
        Label target;
    };

    std::vector<std::string> lines_;
    std::vector<std::optional<std::size_t>> labels_;
    std::vector<Jump> jumps_;
};

} // namespace jftt

#endif
