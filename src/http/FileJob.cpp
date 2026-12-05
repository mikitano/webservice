/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   FileJob.cpp                                        :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: brendos- <brendos-@student.42sp.org.br>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/05 18:30:00 by brendos-          #+#    #+#             */
/*   Updated: 2026/12/05 18:30:00 by brendos-         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "http/FileJob.hpp"

#include <cstdio>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>

// Um read ou um write por aviso do poll, de ate 1 MB.
static const size_t	FILE_CHUNK = 1048576;

FileJob::FileJob()
	: _mode(READ), _fd(-1), _finished(false), _failed(false), _data(),
	  _paths(), _contents(), _index(0), _written(0)
{
}

// Saiu no meio de uma escrita (cliente caiu): apaga o arquivo pela metade.
FileJob::~FileJob()
{
	bool	partial = (_mode == WRITE && !_finished && _fd >= 0);

	closeFd();
	if (partial && _index < _paths.size())
		std::remove(_paths[_index].c_str());
}

bool	FileJob::startRead(const std::string& path)
{
	struct stat	st;

	_mode = READ;
	if (stat(path.c_str(), &st) == 0 && S_ISREG(st.st_mode))
		_data.reserve(static_cast<size_t>(st.st_size) + FILE_CHUNK);
	_fd = open(path.c_str(), O_RDONLY);
	if (_fd < 0)
		return false;
	fcntl(_fd, F_SETFD, FD_CLOEXEC);
	return true;
}

// Os dados vao por swap (sem copiar o upload de novo).
void	FileJob::addWrite(const std::string& path, std::string& data)
{
	_paths.push_back(path);
	_contents.push_back(std::string());
	_contents.back().swap(data);
}

bool	FileJob::startWrite()
{
	_mode = WRITE;
	_index = 0;
	if (_paths.empty())
	{
		_finished = true;
		return true;
	}
	return openNextWrite();
}

// O_EXCL: nunca sobrescreve um arquivo que ja existe.
bool	FileJob::openNextWrite()
{
	_written = 0;
	_fd = open(_paths[_index].c_str(), O_WRONLY | O_CREAT | O_EXCL, 0644);
	if (_fd < 0)
	{
		_failed = true;
		_finished = true;
		return false;
	}
	fcntl(_fd, F_SETFD, FD_CLOEXEC);
	return true;
}

int	FileJob::getReadFd() const { return (_mode == READ) ? _fd : -1; }
int	FileJob::getWriteFd() const { return (_mode == WRITE) ? _fd : -1; }

// Arquivo comum esta sempre pronto para o poll; qualquer aviso nesse fd
// (POLLIN, POLLOUT ou erro) vale como "pode fazer a proxima operacao".
void	FileJob::onEvent(int fd)
{
	if (_finished || _fd < 0 || fd != _fd)
		return;
	if (_mode == READ)
		readChunk();
	else
		writeChunk();
}

void	FileJob::readChunk()
{
	size_t	old = _data.size();

	_data.resize(old + FILE_CHUNK);
	ssize_t	n = read(_fd, &_data[old], FILE_CHUNK);

	if (n > 0)
	{
		_data.resize(old + static_cast<size_t>(n));
		return;
	}
	_data.resize(old);
	if (n == 0)
	{
		closeFd();
		_finished = true;
	}
	else
		fail();
}

void	FileJob::writeChunk()
{
	const std::string&	content = _contents[_index];
	size_t				remaining = content.size() - _written;

	if (remaining > 0)
	{
		size_t	chunk = (remaining < FILE_CHUNK) ? remaining : FILE_CHUNK;
		ssize_t	n = write(_fd, content.data() + _written, chunk);

		if (n <= 0)
		{
			fail();
			return;
		}
		_written += static_cast<size_t>(n);
		if (_written < content.size())
			return;
	}
	closeFd();
	std::string().swap(_contents[_index]);
	++_index;
	if (_index >= _paths.size())
		_finished = true;
	else
		openNextWrite();
}

// Erro de read/write: fecha e, se era escrita, apaga o arquivo pela metade.
void	FileJob::fail()
{
	bool	partial = (_mode == WRITE && _fd >= 0);

	closeFd();
	if (partial && _index < _paths.size())
		std::remove(_paths[_index].c_str());
	_failed = true;
	_finished = true;
}

void	FileJob::closeFd()
{
	if (_fd >= 0)
	{
		close(_fd);
		_fd = -1;
	}
}

FileJob::Mode	FileJob::getMode() const { return _mode; }
bool			FileJob::isFinished() const { return _finished; }
bool			FileJob::failed() const { return _failed; }
std::string&	FileJob::data() { return _data; }
