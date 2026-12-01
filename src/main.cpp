#include "evaluator.hpp"
#include "lexer.hpp"

#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <string_view>

namespace {
constexpr auto usage = "Usage: configc --input FILE --output FILE\n";

struct Options {
    std::string inputPath;
    std::string outputPath;
};

Options readOptions(int argc, char* argv[]) {
    if (argc != 5) {
        throw std::invalid_argument("specify --input and --output");
    }

    Options options;
    for (int i = 1; i < argc; i += 2) {
        const std::string_view flag = argv[i];
        const std::string_view path = argv[i + 1];
        if (flag == "--input" && options.inputPath.empty() && !path.empty()) {
            options.inputPath = path;
        } else if (flag == "--output" && options.outputPath.empty() && !path.empty()) {
            options.outputPath = path;
        } else {
            throw std::invalid_argument("unknown or repeated option, or empty file path");
        }
    }
    return options;
}

Value convert(const std::string& path) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        throw std::runtime_error("cannot open input file");
    }
    const std::string text{std::istreambuf_iterator<char>(input), {}};
    Lexer lexer(text);
    Document document;
    config::Parser(lexer, document).parse();
    return evaluate(document);
}
}

int main(int argc, char* argv[]) {
    if (argc == 2 && std::string_view(argv[1]) == "--help") {
        std::cout << usage;
        return 0;
    }

    Options options;
    try {
        options = readOptions(argc, argv);
    } catch (const std::invalid_argument& error) {
        std::cerr << error.what() << '\n' << usage;
        return 2;
    }

    Value result;
    try {
        result = convert(options.inputPath);
    } catch (const SourceError& error) {
        std::cerr << options.inputPath << ':' << error.position.line << ':' << error.position.column
                  << ": " << error.what() << '\n';
        return 1;
    } catch (const std::exception& error) {
        std::cerr << options.inputPath << ": " << error.what() << '\n';
        return 1;
    }

    try {
        std::ofstream output;
        output.exceptions(std::ios::failbit | std::ios::badbit);
        output.open(options.outputPath, std::ios::binary);
        writeJson(output, result);
        output << '\n';
        output.close();
    } catch (const std::exception& error) {
        std::cerr << options.outputPath << ": cannot write output file (" << error.what() << ")\n";
        return 1;
    }
}
