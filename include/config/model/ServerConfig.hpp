/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ServerConfig.hpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mkitano <mkitano@student.42sp.org.br>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/06 16:23:31 by mkitano           #+#    #+#             */
/*   Updated: 2026/11/29 17:05:46 by mkitano          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef SERVERCONFIG_HPP
#define SERVERCONFIG_HPP

#include <map>
#include <string>
#include <vector>
#include <cstddef>
#include "LocationConfig.hpp"

class ServerConfig {
	private:
		std::string					_host;
		int							_port;
		std::vector<std::string>	_serverNames;
		std::size_t					_clientMaxBodySize;
		std::map<int, std::string>	_errorPages;
		std::vector<LocationConfig>	_locations;

		bool _hasListen;
		bool _hasClientMaxBodySize;

	public:
		ServerConfig();
		ServerConfig(const ServerConfig& copy);
		ServerConfig& operator= (const ServerConfig& rhs);
		~ServerConfig();

		const std::string& getHost() const;
		int getPort() const;
		const std::vector<std::string>& getServerNames() const;
		std::size_t getClientMaxBodySize() const;
		const std::map<int, std::string>& getErrorPages() const;
        std::string getErrorPage(int code) const;
        const std::vector<LocationConfig>& getLocations() const;

		bool hasListen() const;
		bool hasClientMaxBodySize() const;
		
		void setHost(const std::string& host);
        void setPort(int port);
        void setClientMaxBodySize(std::size_t size);

		void addServerName(const std::string& name);
        void addErrorPage(int code, const std::string& path);
        void addLocation(const LocationConfig& location);
};

#endif