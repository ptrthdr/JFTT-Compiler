CXX ?= c++
CPPFLAGS ?=
CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic
LDFLAGS ?=
LDLIBS ?=
FLEX ?= flex
BISON ?= bison
PYTHON ?= python3
VM ?= ./maszyna-wirtualna-cln

.PHONY: all clean test test-lexer test-parser
.DELETE_ON_ERROR:

all: kompilator

kompilator: build/main.o build/lexer.o build/parser.o build/semantics.o build/codegen.o
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

build/main.o: src/main.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -MMD -MP -c $< -o $@

build/semantics.o: src/semantics.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -MMD -MP -c $< -o $@

build/codegen.o: src/codegen.cpp | build
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -MMD -MP -c $< -o $@

build/lexer.cpp: src/lexer.l | build
	$(FLEX) -o $@ $<

build/lexer.o: build/lexer.cpp src/lexer.hpp
	$(CXX) $(CPPFLAGS) -Isrc $(CXXFLAGS) -std=c++17 -MMD -MP -c $< -o $@

build/lexer_test.o: tests/lexer_test.cpp src/lexer.hpp | build
	$(CXX) $(CPPFLAGS) -Isrc $(CXXFLAGS) -std=c++17 -MMD -MP -c $< -o $@

build/lexer_test: build/lexer_test.o build/lexer.o
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

build/parser.cpp: src/parser.y | build
	$(BISON) -o $@ $<

build/parser.o: build/parser.cpp src/parser.hpp src/lexer.hpp
	$(CXX) $(CPPFLAGS) -Isrc $(CXXFLAGS) -std=c++17 -MMD -MP -c $< -o $@

build/parser_test.o: tests/parser_test.cpp src/parser.hpp | build
	$(CXX) $(CPPFLAGS) -Isrc $(CXXFLAGS) -std=c++17 -MMD -MP -c $< -o $@

build/parser_test: build/parser_test.o build/parser.o build/lexer.o
	$(CXX) $(LDFLAGS) $^ $(LDLIBS) -o $@

build:
	mkdir -p $@

test-lexer: build/lexer_test
	./build/lexer_test

test-parser: build/parser_test
	./build/parser_test

test: test-lexer test-parser kompilator
	$(PYTHON) tests/run_tests.py "$(VM)"

clean:
	$(RM) build/main.o build/main.d build/lexer.cpp build/lexer.o build/lexer.d \
	    build/lexer_test.o build/lexer_test.d build/lexer_test \
	    build/parser.cpp build/parser.o build/parser.d \
	    build/parser_test.o build/parser_test.d build/parser_test \
	    build/semantics.o build/semantics.d build/codegen.o build/codegen.d kompilator

-include build/main.d build/lexer.d build/lexer_test.d build/parser.d build/parser_test.d \
         build/semantics.d build/codegen.d
