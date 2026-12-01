CXX ?= c++
BISON ?= bison
CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic

SOURCES = src/main.cpp src/lexer.cpp src/evaluator.cpp
HEADERS = src/lexer.hpp src/evaluator.hpp src/syntax.hpp

.PHONY: all test clean
all: build/configc

build:
	mkdir -p $@

build/parser.hpp: src/parser.y | build
	$(BISON) --defines=$@ --output=build/parser.cpp -Wall -Werror $<

build/parser.cpp: build/parser.hpp
	@test -f $@ || $(BISON) --defines=build/parser.hpp --output=$@ -Wall -Werror src/parser.y

build/parser.o: build/parser.cpp build/parser.hpp src/syntax.hpp src/lexer.hpp
	$(CXX) $(CPPFLAGS) -Isrc -Ibuild $(CXXFLAGS) -std=c++17 -Wno-unused-but-set-variable -c $< -o $@

build/configc: build/parser.o $(SOURCES) $(HEADERS)
	$(CXX) $(CPPFLAGS) -Isrc -Ibuild $(CXXFLAGS) -std=c++17 $(SOURCES) $< $(LDFLAGS) -o $@

test: build/configc
	sh tests/run.sh $<

clean:
	rm -rf build
