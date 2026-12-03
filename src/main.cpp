/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: namatias <namatias@student.42sp.org.br>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/30 20:24:13 by mkitano           #+#    #+#             */
/*   Updated: 2026/12/02 21:43:42 by namatias         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <iostream>
#include <exception>

#include "config/reader/ConfigReader.hpp"
#include "network/Server.hpp"
#include "utils/Logger.hpp"
#include "utils/Utils.hpp"

int main(int argc, char **argv)
{
	/*
	** Ativa e desativa as mensagens de DEBUG de todo o çodigo
	** para ativar mude Logger::SERVER para Logger::DEBUG
	** ou comente a linha 28
	*/
	Logger::setLevel(Logger::SERVER);

	if (argc != 2)
	{
		std::cerr << "Usage: ./webserv <config_file>" << std::endl;
		return 1;
	}
	try
	{
		ConfigReader reader(argv[1]);
		Config config = reader.readConfig();
		Logger::log(Logger::SERVER, "Configuration loaded successfully!");

		Server server(config.getServers());
		server.run();
	}
	catch (const std::exception& e)
	{
		Logger::log(Logger::ERROR, "Webserv startup failed: " + std::string(e.what()));
		return 1;
	}
	
	return 0;
}