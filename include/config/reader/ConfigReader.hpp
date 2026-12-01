/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   ConfigReader.hpp                                   :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: mkitano <mkitano@student.42sp.org.br>      +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/11/29 21:56:12 by mkitano           #+#    #+#             */
/*   Updated: 2026/11/30 01:31:45 by mkitano          ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef CONFIG_READER_HPP
#define CONFIG_READER_HPP

#include <string>
#include "config/model/Config.hpp"

class ConfigReader
{
	private:
		std::string _filePath;

	public:
		ConfigReader();
		ConfigReader(const std::string& filePath);
		~ConfigReader();
		
		Config readConfig();
};

#endif