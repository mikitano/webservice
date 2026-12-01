/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Parser.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mkitano <mkitano@student.42sp.org.br>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/21 10:51:44 by mkitano           #+#    #+#             */
/*   Updated: 2026/12/01 00:11:52 by mkitano          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "config/parser/Parser.hpp"
#include <stdexcept>
#include <sstream>
#include <algorithm>
#include <limits>

void Parser::parseServer(ServerConfig& server)
{
	expect(LBRACE, "'{' after server");
	while (hasNext() && peek().getType() != RBRACE)
	{
		if (peek().getType() != WORD)
			error("Expected a directive inside server", peek().getLine());
		std::string directive = peek().getValue();
		advance();

		if (directive == "location")
			parseLocation(server);
		else
		{
			std::vector<std::string> arguments = readArguments();
			parseServerDirective(server, directive, arguments);
		}
	}
	expect(RBRACE, "'}' to close server");
	if (!server.hasListen())
		error("Missing required 'listen' directive", 0);
}

void Parser::parseLocation(ServerConfig& server)
{
	LocationConfig location;

	if (!hasNext())
		error("Expected a location path", 0);
	if (peek().getType() != WORD)
		error("Expected a location path", peek().getLine());

	std::string path = peek().getValue();
	advance();
	location.setPath(path);
	expect(LBRACE, "'{' after location path");

	while (hasNext() && peek().getType() != RBRACE)
	{
		if (peek().getType() != WORD)
			error("Expected a directive inside location", peek().getLine());
		std::string directive = peek().getValue();
		advance();
		std::vector<std::string> arguments = readArguments();
		parseLocationDirective(location, directive, arguments);
	}
	expect(RBRACE, "'}' to close location");
	if (!location.hasRoot() && !location.hasReturn())
		error("Missing required 'root' directive", 0);
	server.addLocation(location);
}

// Parse Directives

void Parser::parseServerDirective(ServerConfig& server,const std::string& directive,
	const std::vector<std::string>& arguments)
{
	if (directive == "listen")
	{
		if (server.hasListen())
			error("Duplicate listen directive", 0);
		if (arguments.size() != 1)
			error("listen requires exactly one argument", 0);

		std::string host = "0.0.0.0";
		std::string portValue = arguments[0];
		std::size_t colon = portValue.find(':');

		if (colon != std::string::npos)
		{
			if (portValue.find(':', colon + 1) != std::string::npos)
				error("Invalid listen address", 0);
			host = portValue.substr(0, colon);
			portValue = portValue.substr(colon + 1);
			if (!isValidIPv4(host))
				error("Invalid IP address", 0);
		}
		if (portValue.empty())
			error("Invalid port number", 0);
		for (std::size_t i = 0; i < portValue.size(); i++)
		{
			if (portValue[i] < '0' || portValue[i] > '9')
				error("Invalid port number", 0);
		}
		std::stringstream ss(portValue);
		int port;

		if (!(ss >> port))
			error("Invalid port number", 0);
		if (port < 1 || port > 65535)
			error("Port must be between 1 and 65535", 0);
		server.setHost(host);
		server.setPort(port);
	}
	else if (directive == "server_name")
	{
		for (std::size_t i = 0; i < arguments.size(); i++)
			server.addServerName(arguments[i]);
	}
	else if (directive == "client_max_body_size")
	{
		if (server.hasClientMaxBodySize())
			error("Duplicate client_max_body_size directive", 0);
		if (arguments.size() != 1)
			error("client_max_body_size requires exactly one argument", 0);

		std::string value = arguments[0];
		if (value.empty())
			error("Invalid client_max_body_size value", 0);

		std::size_t multiplier = 1;
		char suffix = value[value.size() - 1];

		if (suffix == 'K' || suffix == 'k')
		{
			multiplier = 1024;
			value.erase(value.size() - 1);
		}
		else if (suffix == 'M' || suffix == 'm')
		{
			multiplier = 1024 * 1024;
			value.erase(value.size() - 1);
		}
		if (value.empty())
			error("Invalid client_max_body_size value", 0);

		std::size_t size = 0;
		for (std::size_t i = 0; i < value.size(); i++)
		{
			if (value[i] < '0' || value[i] > '9')
				error("Invalid client_max_body_size value", 0);
			std::size_t digit = value[i] - '0';
			if (size > (std::numeric_limits<std::size_t>::max() - digit) / 10)
				error("client_max_body_size value is too large", 0);
			size = size * 10 + digit;
		}
		if (size == 0)
			error("client_max_body_size must be greater than zero", 0);
		if (size > std::numeric_limits<std::size_t>::max() / multiplier)
			error("client_max_body_size value is too large", 0);
		server.setClientMaxBodySize(size * multiplier);
	}
	else if (directive == "error_page")
	{
		if (arguments.size() < 2)
			error("error_page requires at least two arguments", 0);

		const std::string& path = arguments[arguments.size() - 1];

		for (std::size_t i = 0; i < arguments.size() - 1; i++)
		{
			std::stringstream ss(arguments[i]);
			int code;
			char extra;

			if (!(ss >> code) || (ss >> extra))
				error("Invalid HTTP status code in error_page", 0);
			if (code < 400 || code > 599)
				error("error_page code must be between 400 and 599", 0);
			if (server.getErrorPages().find(code) != server.getErrorPages().end())
				error("Duplicate error_page code", 0);
			server.addErrorPage(code, path);
		}
	}
	else
		error("Unknown server directive '" + directive + "'", 0);
}

void Parser::parseLocationDirective(LocationConfig& location, const std::string& directive,
	const std::vector<std::string>& arguments)
{
	if (directive == "root")
	{
		if (location.hasRoot())
			error("Duplicate root directive", 0);
		if (arguments.size() != 1)
			error("root requires exactly one argument", 0);
		location.setRoot(arguments[0]);
	}
	else if (directive == "index")
	{
		for (std::size_t i = 0; i < arguments.size(); i++)
			location.addIndex(arguments[i]);
	}
	else if (directive == "allow_methods")
	{
		for (std::size_t i = 0; i < arguments.size(); i++)
		{
			if (arguments[i] != "GET" && arguments[i] != "POST" && arguments[i] != "DELETE")
				error("Invalid HTTP method '" + arguments[i] + "'", 0);

			const std::vector<std::string>& methods = location.getAllowedMethods();
			if (std::find(methods.begin(), methods.end(), arguments[i]) == methods.end())
				location.addAllowedMethod(arguments[i]);
		}
	}
	else if (directive == "autoindex")
	{
		if (location.hasAutoindex())
			error("Duplicate autoindex directive", 0);
		if (arguments.size() != 1)
			error("autoindex requires exactly one argument", 0);
		if (arguments[0] == "on")
			location.setAutoindex(true);
		else if (arguments[0] == "off")
			location.setAutoindex(false);
		else
			error("autoindex must be 'on' or 'off'", 0);
	}
 	else if (directive == "upload_store")
	{
		if (location.hasUploadStore())
			error("Duplicate upload_store directive", 0);
		if (arguments.size() != 1)
			error("upload_store requires exactly one argument", 0);
		location.setUploadStore(arguments[0]);
	}
	else if (directive == "client_max_body_size")
	{
		if (location.hasClientMaxBodySize())
			error("Duplicate client_max_body_size directive", 0);
		if (arguments.size() != 1)
			error("client_max_body_size requires exactly one argument", 0);

		const std::string& value = arguments[0];
		std::size_t multiplier = 1;
		std::size_t size = 0;

		if (value.empty())
			error("Invalid client_max_body_size", 0);
		
		std::size_t end = value.size();
		if (value[end - 1] == 'K' || value[end - 1] == 'k')
		{
			multiplier = 1024;
			end--;
		}
		else if (value[end - 1] == 'M' || value[end - 1] == 'm')
		{
			multiplier = 1024 * 1024;
			end--;
		}
		if (end == 0)
			error("Invalid client_max_body_size", 0);
		for (std::size_t i = 0; i < end; i++)
		{
			if (value[i] < '0' || value[i] > '9')
				error("Invalid client_max_body_size", 0);
			std::size_t digit = value[i] - '0';
			if (size > (std::numeric_limits<std::size_t>::max() - digit) / 10)
				error("client_max_body_size is too large", 0);
			size = size * 10 + digit;
		}
		if (size == 0)
			error("client_max_body_size must be greater than zero", 0);
		if (size > std::numeric_limits<std::size_t>::max() / multiplier)
			error("client_max_body_size is too large", 0);
		location.setClientMaxBodySize(size * multiplier);
	}
	else if (directive == "cgi")
	{
		if (arguments.size() != 2)
			error("cgi requires exactly two arguments", 0);
		if (arguments[0].size() < 2 || arguments[0][0] != '.')
			error("Invalid CGI extension", 0);
		if (location.getCgi().find(arguments[0]) != location.getCgi().end())
			error("Duplicate CGI extension", 0);
		location.addCgi(arguments[0], arguments[1]);
	}
	else if (directive == "return")
	{
		if (location.hasReturn())
			error("Duplicate return directive", 0);
		if (arguments.size() != 2)
			error("return requires exactly two arguments", 0);

		std::stringstream ss(arguments[0]);
		int code;
		char extra;

		if (!(ss >> code) || (ss >> extra))
			error("Invalid HTTP status code", 0);
		if (code < 100 || code > 599)
			error("HTTP status code must be between 100 and 599", 0);
		location.setReturn(code, arguments[1]);
	}
	else
		error("Unknown location directive '" + directive + "'", 0);
}

// Create arguments till semicolon

std::vector<std::string> Parser::readArguments()
{
	std::vector<std::string> arguments;
	while (hasNext())
	{
		const Token& token = peek();
		if (token.getType() == SEMICOLON)
		{
			if (arguments.empty())
				error("Directive requires at least one argument", token.getLine());
			advance();
			return arguments;
		}
		if (token.getType() != WORD)
		{
			error("Unexpected token '" + token.getValue() + "', expected an argument or ';'", token.getLine());
			return arguments;
		}
		arguments.push_back(token.getValue());
		advance();
	}
	std::size_t line = 0;
	if (!_tokens.empty())
		line = _tokens.back().getLine();
	error("Expected ';' before end of file", line);
	return arguments;
}

// Returns the current token without advancing

const Token& Parser::peek() const 
{
	if (!hasNext())
		error("Unexpected end of file", 0);
	return (_tokens[_position]);
}

// Advances to the next token

void Parser::advance() {
	if (!hasNext())
		error("Unexpected end of file", 0);
	_position++;
}

// Checks if there are tokens left to read

bool Parser::hasNext() const {
	return (_position < _tokens.size());
}

// Checks if the current token has the expected type

void Parser::expect(TokenType type, const std::string& description)
{
	if (!hasNext())
		error("Expected " + description + ", but reached end of file", 0);

	if (peek().getType() != type)
	{
		std::string message = "Expected " + description + ", found '" + peek().getValue() + "'";
		error(message, peek().getLine());
	}
	advance();
}

// Centralizes parser error messages

void Parser::error(const std::string& message, std::size_t line) const
{
	std::stringstream ss;

	if (line > 0)
		ss << "Parser error at line " << line << ": ";
	else
		ss << "Parser error. ";
	ss << message;
	throw std::runtime_error(ss.str());
}

// Utils

bool Parser::isValidIPv4(const std::string& ip) const
{
	if (ip.empty() || ip[0] == '.' || ip[ip.size() - 1] == '.')
		return false;

	std::stringstream ss(ip);
	std::string part;
	int count = 0;

	while (std::getline(ss, part, '.'))
	{
		if (part.empty())
			return false;
		for (std::size_t i = 0; i < part.size(); i++)
		{
			if (part[i] < '0' || part[i] > '9')
				return false;
		}
		std::stringstream number(part);
		int octet;
		char extra;

		if (!(number >> octet) || (number >> extra))
			return false;
		if (octet < 0 || octet > 255)
			return false;
		count++;
	}
	return (count == 4);
}

// Public

Parser::Parser() : _position(0) {}

Parser::Parser(const std::vector<Token>& tokens) : _tokens(tokens), _position(0) {}

Config Parser::parse()
{
	Config config;
	while (hasNext())
	{
		if (peek().getType() != WORD || peek().getValue() != "server")
			error("Expected 'server'", peek().getLine());
		
		std::size_t serverLine = peek().getLine();
		advance();
		ServerConfig server;
		parseServer(server);

		const std::vector<ServerConfig>& cServers = config.getServers();
		for (std::size_t i = 0; i < cServers.size(); i++)
		{
			if (cServers[i].getHost() == server.getHost() && cServers[i].getPort() == server.getPort())
				error("Duplicate listen address", serverLine);
		}
		config.addServer(server);
	}
	if (config.getServers().empty())
		error("Configuration must contain at least one server", 0);
	return config;
}

Parser::~Parser() {}