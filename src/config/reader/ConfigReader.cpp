/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ConfigReader.cpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mkitano <mkitano@student.42sp.org.br>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/29 21:56:42 by mkitano           #+#    #+#             */
/*   Updated: 2026/11/30 01:34:17 by mkitano          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <vector>
#include "config/reader/ConfigReader.hpp"
#include "config/parser/Parser.hpp"
#include "config/lexer/Lexer.hpp"

ConfigReader::ConfigReader() : _filePath("") {}

ConfigReader::ConfigReader(const std::string& filePath) : _filePath(filePath) {}

ConfigReader::~ConfigReader() {}

Config ConfigReader::readConfig()
{
	std::ifstream file(_filePath.c_str());
	if (!file.is_open())
		throw std::runtime_error("Could not open configuration file: " + _filePath);

	std::stringstream buffer;
	buffer << file.rdbuf();

	if (file.bad())
		throw std::runtime_error("Error while reading configuration file: " + _filePath);
	std::string content = buffer.str();
	file.close();

	Lexer lexer;
	std::vector<Token> tokens = lexer.tokenize(content);

	Parser parser(tokens);
	return parser.parse();
}