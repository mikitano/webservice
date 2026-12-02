/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ServerConfig.hpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: namatias <namatias@student.42sp.org.br>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/06 16:23:31 by mkitano           #+#    #+#             */
/*   Updated: 2026/12/02 13:28:24 by namatias         ###   ########.fr       */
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
		int							_port;
		std::string					_host;
		std::vector<std::string>	_serverNames;
		std::size_t					_clientMaxBodySize;
		std::map<int, std::string>	_errorPages;
		std::vector<LocationConfig>	_locations;

	public:
		ServerConfig();
		ServerConfig(const ServerConfig& copy);
		ServerConfig& operator= (const ServerConfig& rhs);
		~ServerConfig();

		int getPort() const;
		std::string getHost() const;
		const std::vector<std::string>& getServerNames() const;
		std::size_t getClientMaxBodySize() const;
		const std::map<int, std::string>& getErrorPages() const;
        std::string getErrorPage(int code) const;
        const std::vector<LocationConfig>& getLocations() const;

        void setPort(int port);
		void setHost(std::string host);
        void setClientMaxBodySize(std::size_t size);

		void addServerName(const std::string& name);
        void addErrorPage(int code, const std::string& path);
        void addLocation(const LocationConfig& location);
};

#endif