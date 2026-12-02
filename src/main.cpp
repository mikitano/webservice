/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   main.cpp                                           :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mkitano <mkitano@student.42sp.org.br>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/30 20:24:13 by mkitano           #+#    #+#             */
/*   Updated: 2026/12/01 00:20:34 by mkitano          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <iostream>
#include <exception>
#include "config/reader/ConfigReader.hpp"

int main(int argc, char **argv)
{
	if (argc != 2)
	{
		std::cerr << "Usage: ./webserv <config_file>" << std::endl;
		return 1;
	}
	try
	{
		ConfigReader reader(argv[1]);
		Config config = reader.readConfig();

		std::cout << "Configuration loaded successfully!" << std::endl;
		std::cout << "Number of servers: " << config.getServers().size() << std::endl;
	}
	catch (const std::exception& e)
	{
		std::cerr << "Webserv startup failed: " << e.what() << std::endl;
		return 1;
	}
	// variável "config" -----> objeto local da classe Config :D

	// add código do grupo
	
	return 0;
}