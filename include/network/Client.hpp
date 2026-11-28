/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Client.hpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: namatias <namatias@student.42sp.org.br>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/21 18:05:56 by namatias          #+#    #+#             */
/*   Updated: 2026/11/28 15:01:24 by namatias         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef	CLIENT_HPP
#define	CLIENT_HPP

#include "network/ClientInfo.hpp"
#include <netinet/in.h>
#include <cstddef>
#include <ctime>

#define CLIENT_TIMEOUT 60

class Client
{
	private:
		int				_fdClient;
		size_t			_serverID;
		ClientInfo		_info;
		std::time_t		_lastActivity;

		/*
		** Temporario ate ter CGI
		*/
		std::string _recvBuffer;
		std::string _sendBuffer;
		size_t		_sendOffset;
		bool		_closeAfter;

		Client();
		Client(const Client&);
		Client& operator=(const Client&);

	public:
		~Client();

		Client(int, size_t, struct sockaddr_in);
		
		int					getFdClient() const;
		const ClientInfo&	getInfo() const;
		size_t				getServerID() const;

		void	updateActivity();
		bool	isTimedOut(time_t now, time_t timeoutSec) const;

		/*
		** Temporario ate ter CGI
		*/
		enum SendStatus	{ SEND_ERROR, SEND_PARTIAL, SEND_DONE };
		bool			receive();
		bool			hasCompleteRequest() const;
		std::string		getRequest() const;

		void			setResponse(const std::string&, bool);
		bool			hasPendingResponse() const;
		SendStatus		sendResponse();
		bool			closeAfterResponse() const;
		void			resetForNextRequest();
};


#endif