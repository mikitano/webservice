/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   HttpSession.cpp                                    :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: brendos- <brendos-@student.42sp.org.br>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 11:59:17 by brendos-          #+#    #+#             */
/*   Updated: 2026/12/04 11:59:18 by brendos-         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "http/HttpSession.hpp"

#include "cgi/CgiHandler.hpp"
#include "http/FileJob.hpp"

static const size_t	MAX_PENDING_OUTPUT = 1048576;

HttpSession::HttpSession(const ServerConfig& server, const ClientInfo& client,
						 RequestHandler& handler)
	: _request(&server), _client(client), _handler(handler),
	  _output(), _closeAfterSend(false), _peerClosed(false), _cgi(NULL), _cgiServer(NULL),
	  _cgiKeepAlive(false), _cgiHeadOnly(false),
	  _job(NULL), _jobResponse(), _jobServer(NULL), _jobClose(false)
{
}

HttpSession::~HttpSession()
{
	delete _cgi;
	delete _job;
}

void	HttpSession::onReceive(const char* data, size_t len)
{
	if (_closeAfterSend || len == 0)
		return;
	_request.feed(data, len);
	processInput();
}

void	HttpSession::onPeerClosed()
{
	_peerClosed = true;
	processInput();
	if (_cgi == NULL && _job == NULL)
		_closeAfterSend = true;
}

void	HttpSession::onSent(size_t len)
{
	if (len > _output.size())
		len = _output.size();
	_output.erase(0, len);
	processInput();
}

bool	HttpSession::hasOutput() const { return !_output.empty(); }
const std::string&	HttpSession::getOutput() const { return _output; }

bool	HttpSession::shouldClose() const
{
	return _closeAfterSend && _output.empty() && _cgi == NULL && _job == NULL;
}

void	HttpSession::processInput()
{
	while (_cgi == NULL && _job == NULL && !_closeAfterSend
		&& _output.size() <= MAX_PENDING_OUTPUT)
	{
		HttpRequest::ParseStatus	status = _request.feed(NULL, 0);

		if (_request.needsContinue())
		{
			_output += "HTTP/1.1 100 Continue\r\n\r\n";
			_request.continueSent();
		}
		if (status == HttpRequest::PARSE_INCOMPLETE)
		{
			if (_peerClosed)
				_closeAfterSend = true;
			return;
		}
		bool	headOnly = (_request.getMethod() == "HEAD");

		if (status == HttpRequest::PARSE_ERROR)
		{
			HttpResponse	error = _handler.errorResponse(_request.getErrorStatus(),
															_request.getServerConfig());
			error.setHeadOnly(headOnly);
			queue(error, true);
			return;
		}
		bool			keepAlive = _request.isKeepAlive();
		HttpResponse	response;
		CgiHandler*		cgi = NULL;
		FileJob*		job = NULL;

		if (_handler.handle(_request, _client, response, cgi, job))
		{
			response.setHeadOnly(headOnly);
			queue(response, !keepAlive);
		}
		else if (cgi != NULL)
		{
			_cgi = cgi;
			_cgiServer = _request.getServerConfig();
			_cgiKeepAlive = keepAlive;
			_cgiHeadOnly = headOnly;
		}
		else if (job != NULL)
		{
			_job = job;
			_jobResponse = response;
			_jobServer = _request.getServerConfig();
			_jobClose = !keepAlive;
		}
		else
		{
			HttpResponse	error = _handler.errorResponse(500, _request.getServerConfig());
			queue(error, !keepAlive);
		}
		nextRequest();
	}
}

void	HttpSession::nextRequest()
{
	std::string	rest = _request.takeLeftover();

	_request.reset();
	if (!rest.empty())
		_request.feed(rest.data(), rest.size());
}

void	HttpSession::queue(HttpResponse& response, bool closeAfter)
{
	if (closeAfter)
	{
		response.setHeader("Connection", "close");
		_closeAfterSend = true;
	}
	else
		response.setHeader("Connection", "keep-alive");
	if (response.hasBodyFile())
	{
		FileJob*	reader = new FileJob();

		if (reader->startRead(response.getBodyFile()))
		{
			_job = reader;
			_jobResponse = response;
			_jobServer = NULL;
			_jobClose = closeAfter;
			return;
		}
		delete reader;
		bodyFileFailed(response);
	}
	appendOutput(response);
}

void	HttpSession::appendOutput(HttpResponse& response)
{
	std::string	text = response.toString();

	if (_output.empty())
		_output.swap(text);
	else
		_output += text;
}

void	HttpSession::bodyFileFailed(HttpResponse& response)
{
	if (response.keepsBodyOnError())
	{
		response.clearBodyFile();
		return;
	}
	std::string	connection = response.getHeader("Connection");
	bool		headOnly = response.isHeadOnly();

	response = HttpResponse::makeError(500);
	response.setHeader("Connection", connection);
	response.setHeadOnly(headOnly);
}

int	HttpSession::getCgiStdinFd() const
{
	if (_cgi != NULL)
		return _cgi->getStdinFd();
	return (_job == NULL) ? -1 : _job->getWriteFd();
}

int	HttpSession::getCgiStdoutFd() const
{
	if (_cgi != NULL)
		return _cgi->getStdoutFd();
	return (_job == NULL) ? -1 : _job->getReadFd();
}

bool	HttpSession::isWaitingCgi() const { return _cgi != NULL || _job != NULL; }

void	HttpSession::onCgiEvent(int fd, bool readable, bool writable, bool error)
{
	if (fd < 0)
		return;
	if (_cgi == NULL)
	{
		if (_job != NULL)
		{
			_job->onEvent(fd);
			if (_job->isFinished())
				finishJob();
		}
		return;
	}
	if (fd == _cgi->getStdinFd())
	{
		if (writable || error)
			_cgi->onWritable();
	}
	else if (fd == _cgi->getStdoutFd())
	{
		if (readable)
			_cgi->onReadable();
		else if (error)
			_cgi->onHangup();
	}
	if (_cgi->isFinished())
		finishCgi();
}

void	HttpSession::checkTimeout()
{
	if (_cgi != NULL && _cgi->checkTimeout())
		finishCgi();
}

void	HttpSession::finishCgi()
{
	HttpResponse	response;

	{
		CgiResult	result = _cgi->getResult();

		delete _cgi;
		_cgi = NULL;
		response = _handler.cgiResponse(result, _cgiServer);
	}
	if (_cgiHeadOnly)
		response.setHeadOnly(true);
	queue(response, !_cgiKeepAlive);
	processInput();
}

void	HttpSession::finishJob()
{
	FileJob*		job = _job;
	HttpResponse	response = _jobResponse;

	_job = NULL;
	_jobResponse = HttpResponse();
	if (job->getMode() == FileJob::READ)
	{
		if (job->failed())
			bodyFileFailed(response);
		else
		{
			response.swapBody(job->data());
			response.clearBodyFile();
		}
		delete job;
		appendOutput(response);
	}
	else
	{
		bool	failed = job->failed();

		delete job;
		if (failed)
			response = _handler.errorResponse(500, _jobServer);
		queue(response, _jobClose);
	}
	processInput();
}

bool	HttpSession::hasPartialRequest() const
{
	return _cgi == NULL && _job == NULL && _request.hasPartialData();
}

void	HttpSession::onClientTimeout()
{
	if (_cgi != NULL || _job != NULL || _closeAfterSend)
		return;
	if (hasPartialRequest())
	{
		HttpResponse	timeout = _handler.errorResponse(408, _request.getServerConfig());
		queue(timeout, true);
	}
	else
		_closeAfterSend = true;
}
