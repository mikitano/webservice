/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Parser.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mkitano <mkitano@student.42sp.org.br>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/20 19:51:37 by mkitano           #+#    #+#             */
/*   Updated: 2026/11/30 01:31:53 by mkitano          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef PARSER_HPP
#define PARSER_HPP

#include <vector>
#include <string>
#include <cstddef>
#include "config/lexer/Token.hpp"
#include "config/model/Config.hpp"
#include "config/model/ServerConfig.hpp"
#include "config/model/LocationConfig.hpp"

class Parser {
	private:
		std::vector<Token> _tokens;
		std::size_t _position;

		void parseServer(ServerConfig& server);
		void parseLocation(ServerConfig& server);

		void parseServerDirective(ServerConfig& server, const std::string& directive, const std::vector<std::string>& arguments);
		void parseLocationDirective(LocationConfig& location, const std::string& directive, const std::vector<std::string>& arguments);
		
		std::vector<std::string> readArguments();

		const Token& peek() const;
		void advance();
		bool hasNext() const;
		void expect(TokenType type, const std::string& description);

		void error(const std::string& message, std::size_t line) const;

		bool isValidIPv4(const std::string& ip) const;

	public:
		Parser();
		Parser(const std::vector<Token>& tokens);
		~Parser();

		Config parse();
};

#endif