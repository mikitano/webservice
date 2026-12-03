/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Client.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: namatias <namatias@student.42sp.org.br>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/21 20:14:49 by namatias          #+#    #+#             */
/*   Updated: 2026/12/02 22:14:52 by namatias         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "http/HttpSession.hpp"
#include "network/Client.hpp"
#include "utils/Utils.hpp"
#include "utils/Logger.hpp"

#include <unistd.h>

Client::Client(int fd, size_t serverID, const struct sockaddr_in& Addr):
	_fdClient(fd), _serverID(serverID),
	_info(Utils::ipv4ToString(Addr), static_cast<int>(ntohs(Addr.sin_port))),
	_lastActivity(std::time(NULL)), _session(NULL)
{
	Logger::log(Logger::SERVER,
		"Client connected: fd=" + Utils::itoa(this->_fdClient) +
		" from " + this->_info.getRemoteAddr() + ":" +
		Utils::itoa(this->_info.getRemotePort()));
}

Client::~Client()
{
	delete this->_session;
	this->_session = NULL;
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

HttpSession*	Client::getSession() const
{
	return (this->_session);
}

void	Client::setSession(HttpSession* session)
{
	delete this->_session;
	this->_session = session;	
}
