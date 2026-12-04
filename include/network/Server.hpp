/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Server.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: namatias <namatias@student.42sp.org.br>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/23 16:21:09 by namatias          #+#    #+#             */
/*   Updated: 2026/12/02 21:09:47 by namatias         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef	SERVER_HPP
#define	SERVER_HPP

#include "config/model/Config.hpp"
#include "network/Client.hpp"
#include "network/ClientInfo.hpp"
#include "network/LoopingEvent.hpp"
#include "network/SocketServer.hpp"
#include "http/RequestHandler.hpp"

#include <iostream>
#include <map>
#include <vector>

class Server
{
	/*
	** Containers do tipo std::map organizam os dados por pares: 1 - Struct
	** No caso std::map<int, SocketServer*> usamos : 
	**
	** index->first : Representa a porçao KEY (int)
	** index->second : Representa a porçao VALUE (Socket*)
	*/
	private:
		LoopingEvent					_loop;
		std::vector<ServerConfig>		_servers;
		std::map<int, SocketServer*>	_socketServer;
		std::map<int, Client*>			_clients;
		RequestHandler					_handler;
		std::map<int, int>				_cgiFds; // fd do pipe do CGI -> fd do cliente dono

		void	init();
		void	initListener();
		void	coreLooping();
		void	dispatchEvent(const LoopingEvent::FdEvent&);
		
		void	acceptClient(int);
		void	addClient(int, size_t, const struct sockaddr_in&);
		int		acceptFd(int, struct sockaddr_in&);
		void	cleanClientFd(int, const std::string);
		void	checkTimeout(time_t);
		bool	handleReceive(int);
		bool	handleResponse(int);

		void	cleanSocketServer();
		void	cleanClientList();


		/*
		** Integração com CGI
		*/
		bool	syncClient(int fd);
		void	updateCgiFds(int clientFd, int cgiIn, int cgiOut);
		void	handleCgiEvent(int clientFd, const LoopingEvent::FdEvent& event);

		Server();
		Server(const Server&);
		Server& operator=(const Server&);
	public:
		~Server();

		Server(const std::vector<ServerConfig>&);
		
		void	run();
};

#endif