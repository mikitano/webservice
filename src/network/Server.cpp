/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Server.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: namatias <namatias@student.42sp.org.br>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/23 17:32:15 by namatias          #+#    #+#             */
/*   Updated: 2026/12/02 13:19:43 by namatias         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "network/Server.hpp"
#include "network/Signal.hpp"
#include "utils/Utils.hpp"
#include "utils/Logger.hpp"

#include <unistd.h>
#include <sys/socket.h>


Server::Server(const std::vector<ServerConfig>& Servers) 
{
	for (size_t i = 0; i < Servers.size(); i++)
	{
		this->_servers.push_back(Servers[i]);
	}
	Logger::log(Logger::DEBUG, 
		Utils::itoa(_servers.size()) + " server block(s) loaded");
}

Server::~Server()
{
	Server::stop();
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
		catch(const std::exception& e)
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
	try
	{
		Server::init();
		Server::coreLooping();		
	}
	catch(...) { throw; }
}

/*
** Loop principal.
**  1 - wait(1000): espera no poll (ATÉ 1s) e preenche _ready
**      - > 0 -> fds aguardando alguma açao
**		- = 0 -> timeout
**		- < 0 -> o poll falhou ou Ctrl + C foi pressionado
**      		- SE foi sinal -> limpa o ready, volta pro while
**  2 - dispatchEvent() para cada fd pronto
**  3 - checkTimeout(): fecha clientes ociosos, mesmo sem nenhum evento
*/

void	Server::coreLooping()
{
	while (!Signal::requestToStop())
	{
		int pollEvent = this->_loop.wait(1000);
		if (pollEvent > 0)
		{
			const std::vector<LoopingEvent::FdEvent> ready = _loop.getReady();
			for (size_t i = 0; i < ready.size(); i++)
				dispatchEvent(ready[i]);
		}
		checkTimeout(std::time(NULL));
	}
	std::cout << std::endl;
	Logger::log(Logger::SERVER, "Shutdown requested");
}

/*
** Decide o que fazer com o fd pronto
**  1 - Socket Server é um listener: só aceita cliente novo (nunca le nem escreve)
**  2 - fd que nao esta mais em _clients: ja foi fechado nesta volta
**  3 - cliente: le, depois escreve, depois trata o erro.
**      Cada handler devolve false se fechou o cliente (nao usar mais).
**      Ler antes do erro evita perder dados que vieram junto com o HUP.
*/
void	Server::dispatchEvent(const LoopingEvent::FdEvent &event)
{
	int fd = event._fd;

	if (this->_socketServer.count(fd))
	{
		if (event._readable)
			acceptClient(fd);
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

/*
** Interações Server <-> Client
*/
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
	}
	catch (...)
	{
		close(fd);
		Logger::log(Logger::ERROR, "Failed to create client");
		return ;
	}
	this->_clients[fd] = client;
	this->_loop.addFdPoll(fd);
}

/*
** Os dois handlers so sao chamados depois de _clients.count(fd).
** Devolvem true se o cliente continua vivo e false se foi fechado.
*/

// **- ready[i]._readable = Chama o RECV()
// **	- < 0 indica desconexao ou erro -> cleanClientFd() + return ;
// **	- Deu td certo -> verifica se chegou completa
bool	Server::handleReceive(int fd)
{
	Client *client = this->_clients[fd];

	if(!client->receive())
	{
		cleanClientFd(fd, "connection closed on read");
		return (false);
	}
	if (client->hasPendingResponse() || !client->hasCompleteRequest())
		return (true);
	processRequest(fd);
	return (true);
}

// **- ready[i]._writable = verifica se cliente ainda existe (pode ter desconectado)
// **	- Chama SEND()
// **		- < 0 -> cleanClientFd + return;
// **		- SE consumiu td buffer de resposta -> _loop.setPollOut(fd, false) + Att tmp atividade
// **		- Incompleto -> salva oq veio no buffer e da return para ele voltar pro poll
bool	Server::handleResponse(int fd)
{
	Client				*client = this->_clients[fd];
	Client::SendStatus	status = client->sendResponse();

	if (status == Client::SEND_ERROR)
	{
		cleanClientFd(fd, "send failed");
		return (false);
	}
	if (status == Client::SEND_PARTIAL)
		return (true);

	this->_loop.setPollOut(fd, false);
	if (client->closeAfterResponse())
	{
		cleanClientFd(fd, "response sent");
		return (false);
	}
	client->resetForNextRequest();
	if (client->hasCompleteRequest())
		processRequest(fd);
	return (true);	
}

void	Server::cleanClientFd(int fdClient, const std::string warning)
{
	if (_loop.hasFd(fdClient))
		_loop.removeFd(fdClient); 

	std::map<int, Client*>::iterator target = _clients.find(fdClient);

	delete	target->second;
	_clients.erase(target);
	
	Logger::log(Logger::SERVER, 
		"Client fd = " + Utils::itoa(fdClient) + " disconnected: " + warning);
}

void	Server::checkTimeout(time_t now)
{
	std::map<int, Client*>::iterator client = _clients.begin();

	while (client != _clients.end())
	{
		std::map<int, Client*>::iterator current = client++;

		if (current->second->isTimedOut(now, CLIENT_TIMEOUT))
			Server::cleanClientFd(current->first, "timeout");
	}
}

/*
** Limpar todos o std::map e std::vector da nossa classe
*/
void	Server::stop()
{
	Logger::log(Logger::SERVER, "Closing Server");
	
	cleanClientList();
	cleanSocketServer();

	Logger::log(Logger::SERVER, "Server Closed");
}

void	Server::cleanSocketServer()
{
	std::map<int, SocketServer*>::iterator client;
	for (client = _socketServer.begin(); client != _socketServer.end(); client++)
	{
		delete client->second;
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
}



/*
** PROVISORIO: responde 200 fixo para testar o fluxo de ponta a ponta.
** RETIRAR APOS CGI
*/
bool	Server::wantsClose(const std::string &request)
{
	std::string	lower;

	for (size_t i = 0; i < request.size(); i++)
		lower += static_cast<char>(
			std::tolower(static_cast<unsigned char>(request[i])));
	if (lower.find("connection: close") != std::string::npos)
		return (true);

	size_t	eol = lower.find("\r\n");
	if (eol == std::string::npos || eol < 8)
		return (false);
	return (lower.compare(eol - 8, 8, "http/1.0") == 0);
}

void	Server::processRequest(int fd)
{
	Client		*client = this->_clients[fd];
	bool		closeAfter = wantsClose(client->getRequest());
	std::string	connection = "keep-alive";
	std::string	body = "webserv: connection OK\n";
	std::string	response = "HTTP/1.1 200 OK\r\n";

	if (client->getRequest().compare(0, 8, "GET /big") == 0)
		body.assign(5 * 1024 * 1024, 'x');
	if (closeAfter)
		connection = "close";
	response += "Content-Type: text/plain\r\n";
	response += "Content-Length: "
		+ Utils::itoa(static_cast<int>(body.size())) + "\r\n";
	response += "Connection: " + connection + "\r\n\r\n";
	response += body;

	client->setResponse(response, closeAfter);
	this->_loop.setPollOut(fd, true);
	Logger::log(Logger::DEBUG,
		"fd=" + Utils::itoa(fd) + ": request complete, response queued");
}
