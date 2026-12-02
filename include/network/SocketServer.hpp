/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   SocketServer.hpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: namatias <namatias@student.42sp.org.br>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/08 11:31:01 by namatias          #+#    #+#             */
/*   Updated: 2026/12/02 12:58:33 by namatias         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef SOCKETSERVER_HPP
#define SOCKETSERVER_HPP

#include <cstddef>
#include <string>

/*
** Um SocketServer = um listener (host:porta) em estado de listen.
*/ 
class SocketServer
{
	private:
		int			_fd;
		std::string	_host;
		int			_port;
		std::string _hostport;  //para facilitar msg de exception e log, deixa "host:port" pronto
		size_t		_serverID;

		/*
		** Ciclo de vida da criação de um unico socket
		** manter privado garante que nenhuma etapa será chamada sozinha
		*/
		void	init();
		void	binding();
		void	listening();

		SocketServer();
		SocketServer(const SocketServer&);
		SocketServer& operator=(const SocketServer&);
 
	public:
		~SocketServer();
		SocketServer(std::string, int, std::size_t);

		/*
		** Ciclo de vida do socket
		** Cria -> bind -> listening
		** Ordem: socket, SO_REUSEADDR, O_NONBLOCK, FD_CLOEXEC, bind, listen.
		** SE falhar lança exceção correspondente
		*/
		void	createSocket();

		int					getFdSocket() const;
		const std::string&	getHostSocket() const;
		int					getPortSocket() const;
		std::size_t			getServerID() const;
};

#endif
