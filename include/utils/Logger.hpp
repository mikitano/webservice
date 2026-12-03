/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   Logger.hpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: namatias <namatias@student.42sp.org.br>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/11 15:49:55 by namatias          #+#    #+#             */
/*   Updated: 2026/11/11 18:26:45 by namatias         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef LOGGER_HPP
#define LOGGER_HPP

#include <iostream>

class Logger
{
	public:
		enum LogLevel
		{
			DEBUG,
			SERVER,
			ERROR
		};

		static std::string	getLevel(LogLevel level);
		static void			setLevel(LogLevel level);
		static void			log(LogLevel level, const std::string&);

	private:
		static LogLevel	_minLevel;

		Logger();
		Logger(const Logger&);
		Logger& operator=(const Logger&);
		~Logger();
};

#endif
