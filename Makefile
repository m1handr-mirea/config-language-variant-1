CXX ?= c++
BISON ?= bison
CXXFLAGS ?= -O2 -Wall -Wextra -Wpedantic

.PHONY: all clean
all: build/configc

build:
	mkdir -p $@

build/parser.cpp: src/parser.y | build
	$(BISON) --defines=build/parser.hpp --output=$@ -Wall -Werror $<

build/configc: build/parser.cpp src/main.cpp src/lexer.cpp src/lexer.hpp src/syntax.hpp
	$(CXX) $(CPPFLAGS) -Isrc -Ibuild $(CXXFLAGS) -std=c++17 \
		build/parser.cpp src/main.cpp src/lexer.cpp $(LDFLAGS) -o $@

clean:
	rm -rf build
