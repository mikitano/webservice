/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   SocketServer.cpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: namatias <namatias@student.42sp.org.br>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/08 11:31:01 by namatias          #+#    #+#             */
/*   Updated: 2026/12/02 12:59:45 by namatias         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "network/SocketServer.hpp"
#include "utils/Logger.hpp"
#include "utils/Utils.hpp"

#include <cstring>			// memset, strerror
#include <stdexcept>		// std::runtime_error
#include <unistd.h>			// close
#include <cerrno>			// errno
#include <netdb.h>			// getaddrinfo/freeaddrinfo
#include <sys/socket.h>		// socket, bind, listen, setsockopt
#include <netinet/in.h>		// sockaddr_in, htons, htonl

SocketServer::~SocketServer()
{
	if (this->_fd >= 0)
	{
		Logger::log(Logger::DEBUG, 
			"Closing socket. fd = " + Utils::itoa(this->_fd));

		close(this->_fd);
		this->_fd = -1;
	}
}

/*
** _serverID identifica o ServerConfig de onde ele foi criado
** é repassado para a criaçao o construtor do client no accept()
** assim cada client sabe por qual servidor ele se conectou
*/
SocketServer::SocketServer(std::string host, int port, std::size_t serverID):
	_fd(-1), _host(host.empty() ? "0.0.0.0" : host),
	_port(port), _hostport(_host + ":" + Utils::itoa(_port)),
	_serverID(serverID){}

/*
** Cria, faz bind e deixa no estado de listening
** SE falhar lança exceção correspondente
*/
void	SocketServer::createSocket()
{
	/*
	** impede overflow ou uso de portas aleatorias
	** nas proximas etapas com o uso do htons
	*/
	if (this->_port < 1 || this->_port > 65535)
		throw std::runtime_error("Socket: _port int is invalid");
	if (this->_fd >= 0)
		return;
	try
	{
		init();
		binding();
		listening();
	}
	catch(...)
	{
		SocketServer::~SocketServer();
		throw;
	}
}

void	SocketServer::init()
{
	this->_fd = socket(AF_INET, SOCK_STREAM, 0);
	if (this->_fd < 0)
		throw std::runtime_error("Socket: failed to create socket");
	Logger::log(Logger::DEBUG, "Socket created. fd = " + Utils::itoa(this->_fd));
	
	if (!Utils::setReuseAddr(this->_fd) || 
		!Utils::setNonBlocking(this->_fd) ||
		!Utils::setCloexec(this->_fd))
	{
		throw std::runtime_error(
			"Socket failed: " + std::string(std::strerror(errno)));
	}

	Logger::log(Logger::DEBUG, 
		 "Socket options and descriptor flags configured successfully");
}

void	SocketServer::binding()
{
	struct sockaddr_in myAddr;
	std::memset(&myAddr, 0, sizeof(myAddr));
	myAddr.sin_family = AF_INET;
	myAddr.sin_port = htons(this->_port);

	if (this->_host == "0.0.0.0")
		myAddr.sin_addr.s_addr = htonl(INADDR_ANY);
	else
	{
		int status = 0;
		struct addrinfo hints;
		struct addrinfo *res = NULL;

		std::memset(&hints, 0, sizeof(hints));
		hints.ai_family = AF_INET;
		hints.ai_socktype = SOCK_STREAM;
		hints.ai_flags = AI_NUMERICHOST;

		status = getaddrinfo(this->_host.c_str(), NULL, &hints, &res);
		if (status != 0 || res == NULL)
		{
			if (res != NULL)
				freeaddrinfo(res);

			throw std::runtime_error("Socket: host " + this->_host 
				+ " invalid: " + gai_strerror(status));
		}
		myAddr.sin_addr = reinterpret_cast<struct sockaddr_in*>(res->ai_addr)->sin_addr;
		freeaddrinfo(res);
	}

	if (bind(this->_fd, (struct sockaddr *) &myAddr, sizeof (myAddr)) < 0)
		throw std::runtime_error("bind: " + this->_hostport + " " + std::string(std::strerror(errno)));
	Logger::log(Logger::DEBUG, "bind() completed on " + this->_hostport);
}

void	SocketServer::listening()
{
	if (listen(this->_fd, SOMAXCONN) < 0)
	{
		throw std::runtime_error("listen() " + this->_hostport + " fail: "
			+ std::string(std::strerror(errno)));
	}
	Logger::log(Logger::DEBUG, "listen() completed on " + this->_hostport);

	std::string hosturl = this->_host == "0.0.0.0" ? "127.0.0.1" : this->_host;
	Logger::log(Logger::SERVER, "Local test: http://" + hosturl 
		+ ":" + Utils::itoa(this->_port));
}

/*
** Getters
*/
int	SocketServer::getFdSocket() const
{
	return (this->_fd);
}

const std::string& SocketServer::getHostSocket() const
{
	return (this->_host);
}

int	SocketServer::getPortSocket() const
{
	return (this->_port);
}

size_t	SocketServer::getServerID() const
{
	return (this->_serverID);
}
