/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Client.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: namatias <namatias@student.42sp.org.br>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/21 20:14:49 by namatias          #+#    #+#             */
/*   Updated: 2026/11/28 18:47:23 by namatias         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "network/Client.hpp"
#include "utils/Utils.hpp"
#include "utils/Logger.hpp"

#include <unistd.h>

Client::Client(int fd, size_t serverID, struct sockaddr_in Addr):
	_fdClient(fd), _serverID(serverID),
	_info(Utils::ipv4ToString(Addr), static_cast<int>(ntohs(Addr.sin_port))),
	_lastActivity(std::time(NULL)),
	_sendOffset(0), _closeAfter(false)
{
	Logger::log(Logger::SERVER,
		"Client connected: fd=" + Utils::itoa(this->getFdClient()) +
		" from " + this->_info.getRemoteAddr() + ":" +
		Utils::itoa(this->_info.getRemotePort()));
}

Client::~Client()
{
	if (this->_fdClient >= 0)
	{
		Logger::log(Logger::DEBUG, 
			"Closing Client connection. fd = " + Utils::itoa(this->_fdClient));
		close(this->_fdClient);
		this->_fdClient = -1;
	}
}

int	Client::getFdClient() const
{
	return (this->_fdClient);
}

const ClientInfo&	Client::getInfo() const
{
	return (this->_info);
}

size_t	Client::getServerID() const
{
	return (this->_serverID);
}

bool	Client::isTimedOut(time_t now, time_t timeoutSec) const
{
	return ((now - this->_lastActivity) >= timeoutSec);
}

void	Client::updateActivity()
{
	this->_lastActivity = std::time(NULL);
}













/*
** Temporario ate ter CGI
*/

bool	Client::receive()
{
	char	buffer[4096];
	ssize_t	bytes = recv(this->_fdClient, buffer, sizeof(buffer), 0);

	if (bytes <= 0)
		return (false);
	if (this->_recvBuffer.size() + static_cast<size_t>(bytes)
		> 1012)
		return (false);
	this->_recvBuffer.append(buffer, static_cast<size_t>(bytes));
	this->_lastActivity = std::time(NULL);
	return (true);
}

bool	Client::hasCompleteRequest() const
{
	return (this->_recvBuffer.find("\r\n\r\n") != std::string::npos);
}

/*
** Devolve so o cabecalho da primeira requisicao do buffer
** (o cliente pode ter mandado a seguinte junto).
*/
std::string	Client::getRequest() const
{
	size_t	end = this->_recvBuffer.find("\r\n\r\n");

	if (end == std::string::npos)
		return (this->_recvBuffer);
	return (this->_recvBuffer.substr(0, end + 4));
}

void	Client::setResponse(const std::string &response, bool closeAfter)
{
	this->_sendBuffer = response;
	this->_sendOffset = 0;
	this->_closeAfter = closeAfter;
}

bool	Client::hasPendingResponse() const
{
	return (this->_sendOffset < this->_sendBuffer.size());
}

bool	Client::closeAfterResponse() const
{
	return (this->_closeAfter);
}

/*
** descarta so o cabecalho ja atendido (nao trata corpo).
*/

void	Client::resetForNextRequest()
{
	size_t	end = this->_recvBuffer.find("\r\n\r\n");

	if (end == std::string::npos)
		this->_recvBuffer.clear();
	else
		this->_recvBuffer.erase(0, end + 4);
	this->_sendBuffer.clear();
	this->_sendOffset = 0;
	this->_closeAfter = false;
}

/*
** Um send() por chamada, do ponto onde parou (_sendOffset).
*/
Client::SendStatus	Client::sendResponse()
{
	if (!this->hasPendingResponse())
		return (SEND_DONE);

	size_t	left = this->_sendBuffer.size() - this->_sendOffset;
	ssize_t	bytes = send(this->_fdClient,
				this->_sendBuffer.c_str() + this->_sendOffset, left, 0);

	if (bytes <= 0)
		return (SEND_ERROR);
	this->_sendOffset += static_cast<size_t>(bytes);
	this->_lastActivity = std::time(NULL);
	if (this->_sendOffset < this->_sendBuffer.size())
		return (SEND_PARTIAL);
	return (SEND_DONE);
}