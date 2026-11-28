/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   SocketServer.cpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: namatias <namatias@student.42sp.org.br>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/08 11:31:01 by namatias          #+#    #+#             */
/*   Updated: 2026/11/28 15:44:01 by namatias         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "network/SocketServer.hpp"
#include "utils/Logger.hpp"
#include "utils/Utils.hpp"

#include <cstring>        // memset, strerror
#include <stdexcept>      // std::runtime_error
#include <unistd.h>       // close
#include <cerrno>		  // errno
#include <sys/socket.h>   // socket, bind, listen, setsockopt
#include <netinet/in.h>   // sockaddr_in, htons, htonl

SocketServer::~SocketServer()
{
	if (this->_fdSocket >= 0)
	{
		Logger::log(Logger::DEBUG, 
			"Closing socket. fd = " + Utils::itoa(this->_fdSocket));
		close(this->_fdSocket);
		this->_fdSocket = -1;
	}
}

/*
** _serverID identifica o ServerConfig de onde ele foi criado
** é repassado para a criaçao o construtor do client no accept()
** assim cada client sabe por qual servidor ele se conectou
*/
SocketServer::SocketServer(int port, size_t serverID): 
	_fdSocket(-1), _port(port), _serverID(serverID){}

/*
** Resolve a maior parte do ciclo de vida do socket
** Cria, faz bind e deixa no estado de listening
** Ordem com flags: socket, SO_REUSEADDR, O_NONBLOCK, FD_CLOEXEC, bind, listen.
** SE falhar lança exceção correspondente
*/
void	SocketServer::initSocket()
{
	this->_fdSocket = socket(AF_INET, SOCK_STREAM, 0);
	if (this->_fdSocket < 0)
		throw std::runtime_error("Socket: failed to create socket");
	Logger::log(Logger::DEBUG, 
		"Socket created. fd = " + Utils::itoa(this->getFdSocket()));
	

	if (!Utils::setReuseAddr(this->_fdSocket) ||
		!Utils::setNonBlocking(this->_fdSocket) ||
		!Utils::setCloexec(this->_fdSocket))
	{
		throw std::runtime_error("Socket failed: " +
			std::string(std::strerror(errno)));
	}
	Logger::log(Logger::DEBUG,
		 "Socket options and descriptor flags configured successfully");
	

	struct sockaddr_in myAddr;
	memset(&myAddr, 0, sizeof(myAddr));
	myAddr.sin_family = AF_INET;
	myAddr.sin_port = htons(this->_port);
	myAddr.sin_addr.s_addr = htonl(INADDR_ANY);

	if (bind(this->_fdSocket, (struct sockaddr *) &myAddr, sizeof (myAddr)) < 0)
	{
		throw std::runtime_error("bind() failed: " 
			+ std::string(std::strerror(errno)));
	}
	Logger::log(Logger::DEBUG, 
		"bind() completed on port " + Utils::itoa(this->getPortSocket()));
	
	if (listen(this->_fdSocket, SOMAXCONN) < 0)
	{
        throw std::runtime_error("listen() failed: " 
			+ std::string(std::strerror(errno)));
	}
	Logger::log(Logger::DEBUG, "listen() completed");

	Logger::log(Logger::SERVER,
		 "Listening on *:" + Utils::itoa(this->getPortSocket()));
	Logger::log(Logger::SERVER,
		 "Local test: http://127.0.0.1:" + Utils::itoa(this->getPortSocket()));
}

/*
** Getters
*/
int	SocketServer::getFdSocket() const
{
	return (this->_fdSocket);
}

int	SocketServer::getPortSocket() const
{
	return (this->_port);
}

size_t	SocketServer::getServerID() const
{
	return (this->_serverID);
}
