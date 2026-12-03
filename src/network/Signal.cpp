/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Signal.cpp                                         :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: namatias <namatias@student.42sp.org.br>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/25 13:38:43 by namatias          #+#    #+#             */
/*   Updated: 2026/12/02 21:09:59 by namatias         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "network/Signal.hpp"
#include <csignal>

static volatile std::sig_atomic_t g_stop = 0;

void 	Signal::handler(int signum)
{
	(void)signum;
	g_stop = 1;
}

bool	Signal::requestToStop()
{
	return (g_stop != 0);
}

/*
** SIGINT -> macro para sinal Ctrl + C
** SIGPIPE -> macro para o sinal de quando um send() tentar enviar algo para
** um cliente que já desconectou. Assim evita crashar o server inteiro
** SIGTERM -> kill <pid> encerra o server, igual ao Ctrl + C
*/
void	Signal::setSigHandler()
{
	std::signal(SIGINT, Signal::handler);
	std::signal(SIGTERM, Signal::handler);
	std::signal(SIGPIPE, SIG_IGN);
}