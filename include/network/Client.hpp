/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Client.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: namatias <namatias@student.42sp.org.br>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/21 18:05:56 by namatias          #+#    #+#             */
/*   Updated: 2026/12/02 22:15:02 by namatias         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef	CLIENT_HPP
#define	CLIENT_HPP

#include "network/ClientInfo.hpp"
#include <netinet/in.h>
#include <cstddef>
#include <ctime>

#define CLIENT_TIMEOUT 60

class HttpSession;

class Client
{
	private:
		int				_fdClient;
		size_t			_serverID;
		ClientInfo		_info;
		std::time_t		_lastActivity;
		HttpSession*	_session;

		Client();
		Client(const Client&);
		Client& operator=(const Client&);

	public:
		~Client();

		Client(int, size_t, const struct sockaddr_in&);
		
		int					getFdClient() const;
		const ClientInfo&	getInfo() const;
		size_t				getServerID() const;

		void	updateActivity();
		bool	isTimedOut(time_t now, time_t timeoutSec) const;

		HttpSession*	getSession() const;
		void			setSession(HttpSession*);
};

#endif