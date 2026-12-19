#include "parser.hpp"

#include <iostream>

namespace {

void require(bool condition, const char* message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void expect_error(std::string_view source, jftt::SourceLocation location,
                  std::string_view message) {
    jftt::Lexer lexer(source);
    try {
        jftt::parse(lexer);
    } catch (const jftt::ParseError& error) {
        require(error.location.line == location.line &&
                error.location.column == location.column, "Wrong error location");
        require(std::string_view(error.what()).find(message) != std::string_view::npos,
                "Wrong parser diagnostic");
        return;
    }
    throw std::runtime_error("Parser accepted an invalid program");
}

} // namespace

int main() {
    try {
        jftt::Lexer lexer("PROGRAM IS x,y\nBEGIN READ x; WRITE x; WRITE -12; END");
        const auto program = jftt::parse(lexer);
        require(program.declarations.size() == 2, "Wrong declaration count");
        require(program.declarations[0].text == "x" &&
                program.declarations[1].text == "y", "Wrong declaration order");
        require(program.commands.size() == 3, "Wrong command count");
        const auto& read = std::get<jftt::IoCommand>(program.commands[0]);
        require(read.kind == jftt::CommandKind::Read && read.operand.text == "x" &&
                read.location.line == 2 && read.location.column == 7, "Wrong READ");
        const auto& write = std::get<jftt::IoCommand>(program.commands[1]);
        require(write.kind == jftt::CommandKind::Write && write.operand.text == "x" &&
                write.operand.kind == jftt::TokenKind::Identifier, "Wrong WRITE operand");
        const auto& number = std::get<jftt::IoCommand>(program.commands[2]).operand;
        require(number.kind == jftt::TokenKind::Number && number.text == "-12" &&
                number.location.line == 2 && number.location.column == 30, "Wrong literal");

        jftt::Lexer no_declarations("PROGRAM IS BEGIN WRITE 1; END");
        require(jftt::parse(no_declarations).declarations.empty(), "Unexpected declaration");
        expect_error("PROGRAM IS x\nBEGIN READ x\nWRITE x; END", {3, 1}, "syntax error");
        expect_error("PROGRAM IS BEGIN WRITE @; END", {1, 24}, "Invalid token '@'");
        expect_error("PROGRAM IS BEGIN WRITE 1;", {1, 26}, "syntax error");
        expect_error("PROGRAM IS BEGIN END", {1, 18}, "syntax error");
        expect_error("PROGRAM IS BEGIN WRITE 1; END x", {1, 31}, "syntax error");
        expect_error("PROGRAM IS BEGIN WRITE 1 + 2; END", {1, 26}, "syntax error");
        expect_error("PROGRAM IS x BEGIN x := 1 + 2 - 3; END", {1, 31}, "syntax error");
        expect_error("PROGRAM IS BEGIN\nIF 1 = 1\nWRITE 1; ENDIF END",
                     {3, 1}, "syntax error");
        expect_error("PROGRAM IS BEGIN IF 1 = 1 THEN WRITE 1;\nEND",
                     {2, 1}, "syntax error");
        expect_error("PROGRAM IS BEGIN WHILE 1 = 1\nWRITE 1; ENDWHILE END",
                     {2, 1}, "syntax error");
        expect_error("PROGRAM IS BEGIN REPEAT WRITE 1; UNTIL 1 = 1\nEND",
                     {2, 1}, "syntax error");
        expect_error("PROGRAM IS BEGIN FOR i FROM 1 TO 2 DO WRITE i;\nEND",
                     {2, 1}, "syntax error");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
    std::cout << "Parser tests passed\n";
}
