/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Server.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: namatias <namatias@student.42sp.org.br>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/23 17:32:15 by namatias          #+#    #+#             */
/*   Updated: 2026/12/02 22:03:48 by namatias         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "network/Server.hpp"
#include "network/Signal.hpp"
#include "utils/Utils.hpp"
#include "utils/Logger.hpp"

#include <unistd.h>
#include <sys/socket.h>


Server::Server(const std::vector<ServerConfig>& servers): _servers(servers)
{
	Logger::log(Logger::DEBUG, 
		Utils::itoa(_servers.size()) + " server block(s) loaded");
}

Server::~Server()
{
	Logger::log(Logger::SERVER, "Closing Server");

	cleanClientList();
	cleanSocketServer();

	Logger::log(Logger::SERVER, "Server Closed");
}

void	Server::init()
{
	Logger::log(Logger::SERVER, "Starting Server");

	Signal::setSigHandler();
	Server::initListener();

	Logger::log(Logger::SERVER, 
		"Server ready: " + Utils::itoa(_socketServer.size()) + " listener(s)");
}

void	Server::initListener()
{
	for (size_t i = 0; i < this->_servers.size(); i++)
	{
		int port = this->_servers[i].getPort();
		std::string host = this->_servers[i].getHost();
		SocketServer *sock = new SocketServer(host, port, i);
		try
		{
			sock->createSocket();
		}
		catch(...)
		{
			delete sock;
			throw ;
		}
		this->_socketServer[sock->getFdSocket()] = sock;
		this->_loop.addFdPoll(sock->getFdSocket());
	}
}

void	Server::run()
{
	Server::init();
	Server::coreLooping();
}

void	Server::coreLooping()
{
	while (!Signal::requestToStop())
	{
		int pollEvent = this->_loop.wait(1000);
		if (pollEvent > 0)
		{
			const std::vector<LoopingEvent::FdEvent>& ready = _loop.getReady();
			for (size_t i = 0; i < ready.size(); i++)
			{
				if (ready[i]._fd >= 0)
					dispatchEvent(ready[i]);
			}
		}
		checkTimeout(std::time(NULL));
	}
	std::cout << std::endl;
	Logger::log(Logger::SERVER, "Shutdown requested");
}

void	Server::dispatchEvent(const LoopingEvent::FdEvent &event)
{
	int fd = event._fd;

	if (this->_socketServer.count(fd))
	{
		if (event._readable)
			acceptClient(fd);
		return ;
	}

	/*
	** Lida com os eventos do CGI
	*/
	std::map<int, int>::iterator cgi = _cgiFds.find(fd);
	if (cgi != _cgiFds.end())
	{
		handleCgiEvent(cgi->second, event);
		return ;
	}

	if (!this->_clients.count(fd))
		return ;
	if (event._readable && !handleReceive(fd))
		return ;
	if (event._writable && !handleResponse(fd))
		return ;
	if (event._error && _clients.count(fd))
		cleanClientFd(fd, "poll hangup/error");
}

void	Server::acceptClient(int fdServer)
{
	std::map<int, SocketServer*>::iterator serverID;
	serverID = _socketServer.find(fdServer);
	if (serverID == _socketServer.end())
		return ;
	
	struct sockaddr_in	addr;
	int					fdClient = acceptFd(fdServer, addr);
	if (fdClient < 0)
		return ;

	addClient(fdClient, serverID->second->getServerID(), addr);
}

int	Server::acceptFd(int fdServer, struct sockaddr_in &addr)
{
	socklen_t	addrlen = sizeof(addr);
	int			fd = accept(fdServer, (struct sockaddr *)&addr, &addrlen);

	if (fd < 0)
	{
		Logger::log(Logger::DEBUG, "accept() returned no client");
		return (-1);
	}
	if (!Utils::setCloexec(fd) || !Utils::setNonBlocking(fd))
	{
		Logger::log(Logger::ERROR, "Failed to configure client fd");
		close(fd);
		return (-1);
	}
	return (fd);	
}

void	Server::addClient(int fd, size_t serverID,
			const struct sockaddr_in &addr)
{
	Client	*client = NULL;

	try
	{
		client = new Client(fd, serverID, addr);
		// TODO(HttpSession): criar a sessao aqui
	}
	catch (...)
	{
		if (client)
			delete client;
		else
			close(fd);
		close(fd);
		Logger::log(Logger::ERROR, "Failed to create client");
		return ;
	}
	this->_clients[fd] = client;
	this->_loop.addFdPoll(fd);
}

/*
** recv do cliente. Entrega os bytes para a HttpSession (parte do Breno).
**  bytes < 0  -> erro: fecha o cliente (sem olhar errno)
**  bytes == 0 -> cliente parou de enviar, mas pode querer a resposta:
**                nao fecha, so para de pedir POLLIN
**  bytes > 0  -> atualiza atividade e entrega os bytes
** Devolve false se o cliente foi fechado.
*/
bool	Server::handleReceive(int fd)
{
	Client	*client = this->_clients[fd];
	char	buffer[4096];
	ssize_t	bytes = recv(fd, buffer, sizeof(buffer), 0);

	if (bytes < 0)
	{
		cleanClientFd(fd, "recv failed");
		return (false);
	}
	if (bytes == 0)
	{
		this->_loop.setPollIn(fd, false);
		// TODO(HttpSession): session->onPeerClosed();
	}
	else
	{
		client->updateActivity();
		// TODO(HttpSession): session->onReceive(buffer, bytes);
	}
	return (syncClient(fd));
}

/*
** send para o cliente com o que a HttpSession deixou pronto.
**  bytes <= 0 -> erro: fecha o cliente (sem olhar errno)
**  bytes > 0  -> pode ser envio parcial: avisa a sessao quantos foram
** Devolve false se o cliente foi fechado.
*/
bool	Server::handleResponse(int fd)
{
	Client	*client = this->_clients[fd];

	// TODO(HttpSession): trocar o placeholder por
	//   const std::string &out = session->getOutput();
	const std::string	out;

	if (!out.empty())
	{
		ssize_t	bytes = send(fd, out.data(), out.size(), 0);

		if (bytes <= 0)
		{
			cleanClientFd(fd, "send failed");
			return (false);
		}
		client->updateActivity();
		// TODO(HttpSession): session->onSent(bytes);
	}
	return (syncClient(fd));
}

/*
** Mantem o poll igual aos pipes que a sessao tem agora.
** Remove os pipes do cliente que sumiram (-1) e adiciona os novos.
** Com (-1, -1) remove todos (usado no fechamento do cliente).
*/
void	Server::updateCgiFds(int clientFd, int cgiIn, int cgiOut)
{
	std::map<int, int>::iterator it = _cgiFds.begin();

	while (it != _cgiFds.end())
	{
		std::map<int, int>::iterator cur = it++;

		if (cur->second != clientFd || cur->first == cgiIn
			|| cur->first == cgiOut)
			continue ;
		_loop.removeFd(cur->first);
		_cgiFds.erase(cur);
	}
	if (cgiIn >= 0 && !_cgiFds.count(cgiIn))
	{
		_loop.addFdPoll(cgiIn, POLLOUT);
		_cgiFds[cgiIn] = clientFd;
	}
	if (cgiOut >= 0 && !_cgiFds.count(cgiOut))
	{
		_loop.addFdPoll(cgiOut, POLLIN);
		_cgiFds[cgiOut] = clientFd;
	}
}

/*
** Roda depois de QUALQUER chamada a sessao. Devolve false se fechou o cliente.
*/
bool	Server::syncClient(int fd)
{
	// TODO(HttpSession): descomentar quando a sessao existir
	// HttpSession *s = _clients[fd]->getSession();
	// _loop.setPollOut(fd, s->hasOutput());
	// updateCgiFds(fd, s->getCgiStdinFd(), s->getCgiStdoutFd());
	// if (s->shouldClose())
	// {
	// 	cleanClientFd(fd, "session closed");
	// 	return (false);
	// }
	(void)fd;
	return (true);
}

void	Server::handleCgiEvent(int clientFd, const LoopingEvent::FdEvent &event)
{
	if (!_clients.count(clientFd))
		return ;
	// TODO(HttpSession): session->onCgiEvent(event._fd, event._readable,
	//                                        event._writable, event._error);
	(void)event;
	syncClient(clientFd);
}

void	Server::cleanClientFd(int fdClient, const std::string warning)
{
	_loop.removeFd(fdClient); 

	std::map<int, Client*>::iterator target = _clients.find(fdClient);
	if (target == _clients.end())
		return ;

	updateCgiFds(fdClient, -1, -1);
	delete	target->second;
	_clients.erase(target);
	
	Logger::log(Logger::SERVER, 
		"Client fd = " + Utils::itoa(fdClient) + " disconnected: " + warning);
}

void	Server::checkTimeout(time_t now)
{
	std::map<int, Client*>::iterator it = _clients.begin();

	while (it != _clients.end())
	{
		std::map<int, Client*>::iterator cur = it++;

		int		fd = cur->first;
		Client	*client = cur->second;

		// TODO(HttpSession): session->checkTimeout();  (504 do CGI)
		if (!syncClient(fd))
			continue ;
		// TODO(HttpSession): if (session->isWaitingCgi()) continue ;
		if (client->isTimedOut(now, CLIENT_TIMEOUT))
		{
			// TODO(HttpSession): trocar a linha abaixo por
			//   session->onClientTimeout(); client->updateActivity();
			//   syncClient(fd);
			cleanClientFd(fd, "timeout");
		}
	}
}

void	Server::cleanSocketServer()
{
	std::map<int, SocketServer*>::iterator listener;
	for (listener = _socketServer.begin(); listener != _socketServer.end(); listener++)
	{
		delete listener->second;
	}

	Logger::log(Logger::SERVER, 
		"Closed " + Utils::itoa(_socketServer.size()) + " listener(s)");
	this->_socketServer.clear();
}

void	Server::cleanClientList()
{
	std::map<int, Client*>::iterator client;
	for (client =  _clients.begin();  client != _clients.end(); client++)
	{
		delete client->second;
	}

	Logger::log(Logger::SERVER, 
		"Closed " + Utils::itoa(_clients.size()) + " client(s)");
	this->_clients.clear();
	this->_cgiFds.clear();
}
