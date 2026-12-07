//-----------------------------------------------
// Samuel Nuncio
// CMPS 2143 - Object-Oriented Programming
// Purpose: Validate command-line arguments and keep image operations in order.
//------------------------------------------------

#include "Args.h"
#include "Console.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

// Print the problem and usage, then stop before an invalid Args is returned.
[[noreturn]] void fail(const std::string& message) {
    printError(message);
    printUsage();
    std::exit(1);
}

// Check the extension without changing the original filename.
bool isImageFile(const std::string& filename) {
    const auto dot = filename.find_last_of('.');
    if (dot == std::string::npos)
        return false;
    std::string extension = filename.substr(dot);
    std::transform(extension.begin(), extension.end(), extension.begin(),
        [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
    return extension == ".png" || extension == ".jpg" ||
           extension == ".jpeg" || extension == ".bmp";
}

// Separate a flag from an optional value following '='.
std::pair<std::string, std::string> splitEq(const std::string& token) {
    const auto equal = token.find('=');
    if (equal == std::string::npos)
        return {token, ""};
    return {token.substr(0, equal), token.substr(equal + 1)};
}

// Negative integers are values, while -g and --blur are options.
bool looksLikeOption(const std::string& token) {
    return token.size() > 1 && token[0] == '-' &&
           !std::isdigit(static_cast<unsigned char>(token[1]));
}

// Take an inline value or advance to the next token after checking bounds.
std::string takeValue(const std::string& flag, const std::string& inlineValue,
                      bool hasEqual, const std::vector<std::string>& tokens,
                      std::size_t& index) {
    if (hasEqual) {
        if (inlineValue.empty())
            fail("'" + flag + "' requires an integer value after '='");
        return inlineValue;
    }
    if (index + 1 >= tokens.size())
        fail("'" + flag + "' requires an integer value");
    const std::string& value = tokens[++index];
    if (looksLikeOption(value))
        fail("'" + flag + "' expected a value but got option '" + value + "'");
    return value;
}

// Require a complete signed decimal integer, including overflow checking.
int toInt(const std::string& flag, const std::string& text) {
    const std::size_t first = !text.empty() && (text[0] == '-' || text[0] == '+') ? 1 : 0;
    if (first == text.size() || !std::all_of(text.begin() + first, text.end(),
        [](unsigned char ch) { return std::isdigit(ch) != 0; }))
        fail("invalid integer for '" + flag + "': '" + text + "'");
    try {
        std::size_t used = 0;
        int value = std::stoi(text, &used);
        if (used != text.size())
            fail("invalid integer for '" + flag + "': '" + text + "'");
        return value;
    } catch (const std::exception&) {
        fail("invalid or oversized integer for '" + flag + "': '" + text + "'");
    }
}

} // namespace

/*
Description:    Validates filenames and parses all options in the order typed.
Parameters:     The argument count and argument strings supplied to main.
Returns:        A validated Args object, or exits with an error and usage.
*/
Args Args::parse(int argc, char* argv[]) {
    Args args;
    std::vector<std::string> tokens(argv + 1, argv + argc);
    if (tokens.empty())
        fail("input and output files are required");
    if (tokens.size() < 2)
        fail("output file is required");

    args.input = tokens[0];
    args.output = tokens[1];
    if (!isImageFile(args.input))
        fail("input must be an image file (.png, .jpg, .jpeg, .bmp): '" + args.input + "'");
    if (!isImageFile(args.output))
        fail("output must be an image file (.png, .jpg, .jpeg, .bmp): '" + args.output + "'");

    for (std::size_t i = 2; i < tokens.size(); ++i) {
        const auto option = splitEq(tokens[i]);
        const std::string& flag = option.first;
        const bool hasEqual = tokens[i].find('=') != std::string::npos;
        if (flag == "--brighten" || flag == "-b" || flag == "--rotate" || flag == "-r") {
            int value = toInt(flag, takeValue(flag, option.second, hasEqual, tokens, i));
            if (flag == "--brighten" || flag == "-b") {
                if (value < -255 || value > 255)
                    fail("'" + flag + "' must be in [-255, 255]: '" + std::to_string(value) + "'");
                args.order.push_back({"brighten", value});
            } else {
                if (value != 0 && value != 90 && value != 180 && value != 270)
                    fail("'" + flag + "' must be one of {0, 90, 180, 270}: '" + std::to_string(value) + "'");
                args.order.push_back({"rotate", value});
            }
        } else if (flag == "--grayscale" || flag == "-g" ||
                   flag == "--blur" || flag == "-l" ||
                   flag == "--flipH" || flag == "-h" ||
                   flag == "--flipV" || flag == "-v" || flag == "--open") {
            if (hasEqual)
                fail("'" + flag + "' does not take a value: '" + tokens[i] + "'");
            if (flag == "--open")
                args.open = true;
            else if (flag == "--grayscale" || flag == "-g")
                args.order.push_back({"grayscale", 0});
            else if (flag == "--blur" || flag == "-l")
                args.order.push_back({"blur", 0});
            else if (flag == "--flipH" || flag == "-h")
                args.order.push_back({"flipH", 0});
            else
                args.order.push_back({"flipV", 0});
        } else {
            fail("unknown option '" + tokens[i] + "'");
        }
    }
    return args;
}

/*
Description:    Displays the filenames and ordered operation labels.
Parameters:     Uses this object's validated settings without changing them.
Returns:        Nothing, but prints the three summary lines to cout.
*/
void Args::print() const {
    std::cout << "INPUT   : " << input << "\n";
    std::cout << "OUTPUT  : " << output << "\n";
    std::cout << "ORDER   :";
    for (const Operation& operation : order)
        std::cout << " " << operation.label();
    std::cout << "\n";
}
