
#include "config/lexer/Lexer.hpp"
#include "config/parser/Parser.hpp"
#include <iostream>
#include <string>
#include <vector>
#include <exception>

int main()
{
    std::string content =
        "server {\n"
        "    listen 127.0.0.1:8080;\n"
        "    location / {\n"
        "        root ./www;\n"
        "    }\n"
        "}\n"
        "server {\n"
        "    listen 127.0.0.2:8080;\n"
        "    location / {\n"
        "        root ./second;\n"
        "    }\n"
        "}\n";

    try
    {
        Lexer lexer;
        std::vector<Token> tokens = lexer.tokenize(content);

        Parser parser(tokens);
        Config config = parser.parse();

        std::cout << "Parsing successful!" << std::endl;
    }
    catch (const std::exception& e)
    {
        std::cout << "Parsing failed: " << e.what() << std::endl;
    }

    return (0);
}
