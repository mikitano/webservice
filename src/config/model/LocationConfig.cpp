/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   LocationConfig.cpp                                 :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mkitano <mkitano@student.42sp.org.br>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/09 14:44:50 by mkitano           #+#    #+#             */
/*   Updated: 2026/11/29 17:36:02 by mkitano          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "config/model/LocationConfig.hpp"
#include <cstddef>

LocationConfig::LocationConfig()
	: _autoindex(false),
	  _clientMaxBodySize(0),
	  _hasReturn(false),
	  _hasRoot(false),
	  _hasAutoindex(false),
	  _hasUploadStore(false),
	  _hasClientMaxBodySize(false),
	  _returnCode(0) {}


LocationConfig::LocationConfig(const LocationConfig& copy)
{
	*this = copy;
}

LocationConfig& LocationConfig::operator=(const LocationConfig& rhs)
{
	if (this != &rhs)
	{
		_path = rhs._path;
		_root = rhs._root;
		_index = rhs._index;
		_allowedMethods = rhs._allowedMethods;
		_autoindex = rhs._autoindex;
		_uploadStore = rhs._uploadStore;
		_cgi = rhs._cgi;
		_clientMaxBodySize = rhs._clientMaxBodySize;
		_hasReturn = rhs._hasReturn;
		_hasRoot = rhs._hasRoot;
		_hasAutoindex = rhs._hasAutoindex;
		_hasUploadStore = rhs._hasUploadStore;
		_hasClientMaxBodySize = rhs._hasClientMaxBodySize;
		_returnCode = rhs._returnCode;
		_returnUrl = rhs._returnUrl;
	}
	return (*this);
}

LocationConfig::~LocationConfig() {}

bool LocationConfig::isMethodAllowed(const std::string& method) const
{
	for (std::size_t i = 0; i < _allowedMethods.size(); i++)
	{
		if (_allowedMethods[i] == method)
			return true;
	}
	return false;
}

bool LocationConfig::hasReturn() const
{
	return (_hasReturn);
}

bool LocationConfig::hasRoot() const
{
	return (_hasRoot);
}

bool LocationConfig::hasAutoindex() const
{
	return (_hasAutoindex);
}

bool LocationConfig::hasUploadStore() const
{
	return (_hasUploadStore);
}

bool LocationConfig::hasClientMaxBodySize() const
{
	return (_hasClientMaxBodySize);
}

// getters

const std::string& LocationConfig::getPath() const
{
	return (_path);
}

const std::string& LocationConfig::getRoot() const
{
	return (_root);
}

const std::vector<std::string>& LocationConfig::getIndex() const
{
	return (_index);
}

const std::vector<std::string>& LocationConfig::getAllowedMethods() const
{
	return (_allowedMethods);
}

bool LocationConfig::getAutoindex() const
{
	return (_autoindex);
}

const std::string& LocationConfig::getUploadStore() const
{
	return (_uploadStore);
}

const std::map<std::string, std::string>& LocationConfig::getCgi() const
{
	return (_cgi);
}

int LocationConfig::getReturnCode() const
{
	return (_returnCode);
}

const std::string& LocationConfig::getReturnUrl() const
{
	return (_returnUrl);
}

std::size_t LocationConfig::getClientMaxBodySize() const
{
	return (_clientMaxBodySize);
}

// setters

void LocationConfig::setPath(const std::string& path)
{
	_path = path;
}

void LocationConfig::setRoot(const std::string& root)
{
	_hasRoot = true;
	_root = root;
}

void LocationConfig::setAutoindex(bool autoindex)
{
	_hasAutoindex = true;
	_autoindex = autoindex;
}

void LocationConfig::setUploadStore(const std::string& path)
{
	_hasUploadStore = true;
	_uploadStore = path;
}

void LocationConfig::setReturn(int code, const std::string& url)
{
	_hasReturn = true;
	_returnCode = code;
	_returnUrl = url;
}

void LocationConfig::setClientMaxBodySize(std::size_t size)
{
	_hasClientMaxBodySize = true;
	_clientMaxBodySize = size;
}

// adders

void LocationConfig::addIndex(const std::string& index)
{
	_index.push_back(index);
}

void LocationConfig::addAllowedMethod(const std::string& method)
{
	_allowedMethods.push_back(method);
}

void LocationConfig::addCgi(const std::string& extension, const std::string& interpreter)
{
	_cgi[extension] = interpreter;
}