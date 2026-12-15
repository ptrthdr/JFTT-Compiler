#include "lexer.hpp"

#include <initializer_list>
#include <iostream>
#include <stdexcept>

namespace {

using jftt::Lexer;
using jftt::Token;
using jftt::TokenKind;

void check(std::string_view source, std::initializer_list<Token> expected) {
    Lexer lexer(source);
    for (const auto& wanted : expected) {
        const auto token = lexer.next();
        if (token.kind != wanted.kind || token.text != wanted.text ||
            token.location.line != wanted.location.line ||
            token.location.column != wanted.location.column) {
            std::cerr << "Unexpected token '" << token.text << "' at "
                      << token.location.line << ':' << token.location.column << '\n';
            throw std::runtime_error("Token differs from expected token");
        }
    }
}

} // namespace

int main() {
    using Kind = TokenKind;
    try {
        check("PROGRAM IS x\nBEGIN READ x; WRITE x; END", {
            {Kind::Program, "PROGRAM", {1, 1}}, {Kind::Is, "IS", {1, 9}},
            {Kind::Identifier, "x", {1, 12}}, {Kind::Begin, "BEGIN", {2, 1}},
            {Kind::Read, "READ", {2, 7}}, {Kind::Identifier, "x", {2, 12}},
            {Kind::Semicolon, ";", {2, 13}}, {Kind::Write, "WRITE", {2, 15}},
            {Kind::Identifier, "x", {2, 21}}, {Kind::Semicolon, ";", {2, 22}},
            {Kind::End, "END", {2, 24}}, {Kind::EndOfInput, "", {2, 27}},
        });
        check("\xEF\xBB\xBF" "# ignored @\r\n\t_sum:=x-12;\r\n@# final comment", {
            {Kind::Identifier, "_sum", {2, 2}}, {Kind::Assign, ":=", {2, 6}},
            {Kind::Identifier, "x", {2, 8}}, {Kind::Minus, "-", {2, 9}},
            {Kind::Number, "12", {2, 10}}, {Kind::Semicolon, ";", {2, 12}},
            {Kind::Invalid, "@", {3, 1}}, {Kind::EndOfInput, "", {3, 17}},
        });
        check("ENDIF ENDIFX >= <= != > < =", {
            {Kind::EndIf, "ENDIF", {1, 1}}, {Kind::Invalid, "ENDIFX", {1, 7}},
            {Kind::GreaterEqual, ">=", {1, 14}}, {Kind::LessEqual, "<=", {1, 17}},
            {Kind::NotEqual, "!=", {1, 20}}, {Kind::Greater, ">", {1, 23}},
            {Kind::Less, "<", {1, 25}}, {Kind::Equal, "=", {1, 27}},
            {Kind::EndOfInput, "", {1, 28}},
        });
        check("", {{Kind::EndOfInput, "", {1, 1}}, {Kind::EndOfInput, "", {1, 1}}});
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    std::cout << "Lexer tests passed\n";
}
