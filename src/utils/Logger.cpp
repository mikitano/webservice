/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Logger.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: namatias <namatias@student.42sp.org.br>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/11 18:27:01 by namatias          #+#    #+#             */
/*   Updated: 2026/11/11 18:29:37 by namatias         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "utils/Logger.hpp"

/*
** Inicia com o valor padrao de nivel mais baixo 
** caso ninguem mude o level na main mostra tds os logs
*/
Logger::LogLevel	Logger::_minLevel = Logger::DEBUG;

void	Logger::log(LogLevel level, const std::string& msg)
{
	if (level < _minLevel)
   		return;
	std::cout << getLevel(level) << msg << std::endl;
}

void Logger::setLevel(LogLevel level)
{
    _minLevel = level;
}

std::string	Logger::getLevel(LogLevel level)
{
	switch (level) 
	{
		case SERVER:
			return "\033[1;32m[SERVER]\033[0m ";
		case ERROR:
			return "\033[1;31m[ERROR]\033[0m ";
    	case DEBUG:
			return "\033[1;34m[DEBUG]\033[0m ";
		default:
            return "[DEFAULT] ";
    }
}