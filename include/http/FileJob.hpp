/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   FileJob.hpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: brendos- <brendos-@student.42sp.org.br>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/05 18:30:00 by brendos-          #+#    #+#             */
/*   Updated: 2026/12/05 18:30:00 by brendos-         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#ifndef FILEJOB_HPP
#define FILEJOB_HPP

#include <cstddef>
#include <string>
#include <vector>

class FileJob
{
	public:
		enum Mode
		{
			READ,
			WRITE
		};

		FileJob();
		~FileJob();

		bool				startRead(const std::string& path);
		void				addWrite(const std::string& path, std::string& data);
		bool				startWrite();

		int					getReadFd() const;
		int					getWriteFd() const;
		void				onEvent(int fd);

		Mode				getMode() const;
		bool				isFinished() const;
		bool				failed() const;
		std::string&		data();

	private:
		FileJob(const FileJob&);
		FileJob& operator=(const FileJob&);

		void	readChunk();
		void	writeChunk();
		bool	openNextWrite();
		void	closeFd();
		void	fail();

		Mode						_mode;
		int							_fd;
		bool						_finished;
		bool						_failed;
		std::string					_data;
		std::vector<std::string>	_paths;
		std::vector<std::string>	_contents;
		size_t						_index;
		size_t						_written;
};

#endif
