#include "lexer.hpp"

#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <string_view>

int main(int argc, char* argv[]) {
    if (argc != 3 || std::string_view(argv[1]) != "--input") {
        std::cerr << "Usage: configc --input FILE\n";
        return 2;
    }

    const std::string inputPath = argv[2];
    try {
        std::ifstream input(inputPath);
        if (!input) {
            throw std::runtime_error("cannot open input file");
        }
        const std::string text{std::istreambuf_iterator<char>(input), {}};
        Lexer lexer(text);
        Document document;
        config::Parser(lexer, document).parse();
    } catch (const SourceError& error) {
        std::cerr << inputPath << ':' << error.position.line << ':' << error.position.column
                  << ": " << error.what() << '\n';
        return 1;
    } catch (const std::exception& error) {
        std::cerr << inputPath << ": " << error.what() << '\n';
        return 1;
    }
}
