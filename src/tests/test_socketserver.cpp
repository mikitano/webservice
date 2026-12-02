/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   test_socketserver.cpp                              :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: namatias <namatias@student.42sp.org.br>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/02 14:40:10 by namatias          #+#    #+#             */
/*   Updated: 2026/12/02 14:40:24 by namatias         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include <iostream>
#include <vector>
#include <utility>
#include <cstdlib>
#include <unistd.h>
#include "network/SocketServer.hpp"

int main(int argc, char** argv) 
{
    std::vector<std::pair<std::string, int> >	configs;

	if (argc == 1)
		configs.push_back(std::make_pair("0.0.0.0", 8080));
	else if (argc % 2 == 0)
	{
		std::cerr << "Uso: ./webserv [host1 port1] [host2 port2] ..." << std::endl;
		return 1;
	}
	else
	{
		for (int i = 1; i < argc; i += 2)
		{
			std::string	host = argv[i];
			int			port = std::atoi(argv[i + 1]);
			configs.push_back(std::make_pair(host, port));
		}
	}

    std::vector<SocketServer*>	sockets;
    try
	{
        for (size_t i = 0; i < configs.size(); ++i)
		{
			SocketServer*	sock = new SocketServer(configs[i].first, configs[i].second, i);
			sockets.push_back(sock);
			sock->createSocket();
		}
		sleep(20);
    } catch (const std::exception& e)
	{
		std::cerr << "erro: " << e.what() << std::endl;
		for (size_t i = 0; i < sockets.size(); ++i)
			delete sockets[i];
		return 1;
	}

	for (size_t i = 0; i < sockets.size(); ++i)
		delete sockets[i];
	return 0;
}
