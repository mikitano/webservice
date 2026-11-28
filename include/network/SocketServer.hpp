/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   SocketServer.hpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: namatias <namatias@student.42sp.org.br>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/08 11:31:01 by namatias          #+#    #+#             */
/*   Updated: 2026/11/28 12:52:11 by namatias         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef SOCKETSERVER_HPP
#define SOCKETSERVER_HPP

#include <cstddef>

/*
** Um SocketServer = um listener (host:porta) em estado de listen.
*/ 
class SocketServer
{
	private:
		int									_fdSocket;
		int									_port;
		size_t								_serverID;

		SocketServer();
		SocketServer(const SocketServer&);
		SocketServer&	operator=(const SocketServer&);
 
	public:
		~SocketServer();
		SocketServer(int, size_t);

		/*
		** Resolve todo a maior parte do ciclo de vida do socket
		** Cria, bind e deixa no estado de listening
		** Ordem: socket, SO_REUSEADDR, O_NONBLOCK, FD_CLOEXEC, bind, listen.
		** SE falhar lança exceção correspondente
		*/
		void	initSocket();

		int		getFdSocket() const;
		int		getPortSocket() const;
		size_t	getServerID() const;
};

#endif
