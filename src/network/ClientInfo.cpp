/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ClientInfo.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: namatias <namatias@student.42sp.org.br>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/21 17:42:18 by namatias          #+#    #+#             */
/*   Updated: 2026/11/28 15:01:01 by namatias         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "network/ClientInfo.hpp"

ClientInfo::ClientInfo(const std::string& remoteAddr, int remotePort):
	_remoteAddr(remoteAddr), _remotePort(remotePort) {}

ClientInfo::~ClientInfo() {}

const std::string&	ClientInfo::getRemoteAddr() const
{
	return (this->_remoteAddr);
}

int	ClientInfo::getRemotePort() const
{
	return (this->_remotePort);
}
