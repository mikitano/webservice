/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ServerConfig.cpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mkitano <mkitano@student.42sp.org.br>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/09 14:44:59 by mkitano           #+#    #+#             */
/*   Updated: 2026/11/29 17:40:02 by mkitano          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "config/model/ServerConfig.hpp"

ServerConfig::ServerConfig()
	: _host(""),
	  _port(0),
	  _clientMaxBodySize(0),
	  _hasListen(false),
	  _hasClientMaxBodySize(false) {}

ServerConfig::ServerConfig(const ServerConfig& copy)
{
	*this = copy;
}

ServerConfig& ServerConfig::operator=(const ServerConfig& rhs)
{
	if (this != &rhs)
	{
		_host = rhs._host;
		_port = rhs._port;
		_serverNames = rhs._serverNames;
		_clientMaxBodySize = rhs._clientMaxBodySize;
		_errorPages = rhs._errorPages;
		_locations = rhs._locations;
		_hasListen = rhs._hasListen;
		_hasClientMaxBodySize = rhs._hasClientMaxBodySize;
	}
	return (*this);
}

ServerConfig::~ServerConfig() {}

// getters

const std::string& ServerConfig::getHost() const
{
	return (_host);
}

int ServerConfig::getPort() const
{
	return (_port);
}

const std::vector<std::string>& ServerConfig::getServerNames() const
{
	return (_serverNames);
}

std::size_t ServerConfig::getClientMaxBodySize() const
{
	return (_clientMaxBodySize);
}

const std::map<int, std::string>& ServerConfig::getErrorPages() const
{
	return (_errorPages);
}

std::string ServerConfig::getErrorPage(int code) const
{
	std::map<int, std::string>::const_iterator it;
	it = _errorPages.find(code);

	if (it != _errorPages.end())
		return (it->second);
	return ("");
}

const std::vector<LocationConfig>& ServerConfig::getLocations() const
{
	return (_locations);
}

bool ServerConfig::hasListen() const
{
	return (_hasListen);
}

bool ServerConfig::hasClientMaxBodySize() const
{
	return (_hasClientMaxBodySize);
}

// setters

void ServerConfig::setHost(const std::string& host)
{
	_host = host;
}

void ServerConfig::setPort(int port)
{
	_hasListen = true;
	_port = port;
}

void ServerConfig::setClientMaxBodySize(std::size_t size)
{
	_hasClientMaxBodySize = true;
	_clientMaxBodySize = size;
}

// adders

void ServerConfig::addServerName(const std::string& name)
{
	_serverNames.push_back(name);
}

void ServerConfig::addErrorPage(int code, const std::string& path)
{
	_errorPages[code] = path;
}

void ServerConfig::addLocation(const LocationConfig& location)
{
	_locations.push_back(location);
}