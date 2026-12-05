/* ************************************************************************** */
/*                                                                            */
/*                                                        :::      ::::::::   */
/*   CgiHandler.cpp                                     :+:      :+:    :+:   */
/*                                                    +:+ +:+         +:+     */
/*   By: brendos- <brendos-@student.42sp.org.br>    +#+  +:+       +#+        */
/*                                                +#+#+#+#+#+   +#+           */
/*   Created: 2026/12/04 11:58:26 by brendos-          #+#    #+#             */
/*   Updated: 2026/12/04 11:58:27 by brendos-         ###   ########.fr       */
/*                                                                            */
/* ************************************************************************** */

#include "cgi/CgiHandler.hpp"

#include <csignal>
#include <fcntl.h>
#include <sstream>
#include <sys/wait.h>
#include <unistd.h>

#include "cgi/CgiEnv.hpp"

static const size_t	READ_CHUNK = 65536;
static const size_t	MAX_OUTPUT = 256 * 1024 * 1024;
// Teto do CGI inteiro, mesmo com o script lendo/escrevendo sem parar.
static const time_t	MAX_TOTAL_TIME = 60;

CgiHandler::CgiHandler(const CgiParams& params, time_t timeoutSec)
	: _params(params), _state(IDLE), _pid(-1), _stdinFd(-1), _stdoutFd(-1),
	  _written(0), _output(), _startTime(0), _lastIo(0), _timeout(timeoutSec),
	  _exitStatus(0), _reaped(false)
{
}

CgiHandler::~CgiHandler()
{
	if (_pid > 0 && !_reaped)
	{
		kill(_pid, SIGKILL);
		waitpid(_pid, NULL, 0);
	}
	closeStdin();
	closeStdout();
}

static void	setCloseOnExec(int fd)
{
	fcntl(fd, F_SETFD, FD_CLOEXEC);
}

static std::string	numToString(size_t n)
{
	std::ostringstream	oss;

	oss << n;
	return oss.str();
}

// O filho faz chdir(pasta do script) antes do execve, entao um interpretador
// relativo do .conf (ex.: "./cgi_tester", relativo a pasta onde o webserv
// roda) seria procurado dentro da pasta do script. Aqui ele e reescrito como
// visto de dentro dela: dir "./tester-42/www/directory" -> "../../../" + path.
// Caminho absoluto, dir absoluto ou dir com ".." ficam como estao.
static std::string	fromScriptDir(const std::string& dir, const std::string& path)
{
	if (path.empty() || path[0] == '/' || dir.empty() || dir[0] == '/')
		return path;
	std::string	up;
	size_t		start = 0;

	while (start <= dir.size())
	{
		size_t		slash = dir.find('/', start);
		size_t		end = (slash == std::string::npos) ? dir.size() : slash;
		std::string	seg = dir.substr(start, end - start);

		if (seg == "..")
			return path;
		if (!seg.empty() && seg != ".")
			up += "../";
		if (slash == std::string::npos)
			break;
		start = slash + 1;
	}
	return up + path;
}

bool	CgiHandler::start()
{
	if (_state != IDLE)
		return false;

	int	toChild[2];
	int	fromChild[2];

	if (pipe(toChild) < 0)
		return false;
	if (pipe(fromChild) < 0)
	{
		close(toChild[0]);
		close(toChild[1]);
		return false;
	}

	setCloseOnExec(toChild[0]);
	setCloseOnExec(toChild[1]);
	setCloseOnExec(fromChild[0]);
	setCloseOnExec(fromChild[1]);

	CgiEnv	env;
	env.set("GATEWAY_INTERFACE", "CGI/1.1");
	env.set("SERVER_PROTOCOL", "HTTP/1.1");
	env.set("SERVER_SOFTWARE", "webserv/1.0");
	env.set("REDIRECT_STATUS", "200");
	env.set("REQUEST_METHOD", _params.method);
	env.set("QUERY_STRING", _params.queryString);
	env.set("REQUEST_URI", _params.requestUri);
	env.set("SCRIPT_NAME", _params.scriptName);

	const std::string&	scriptArg = _params.scriptFile.empty()
		? _params.scriptPath : _params.scriptFile;
	env.set("SCRIPT_FILENAME", scriptArg);
	env.set("PATH_INFO", _params.pathInfo);
	if (!_params.pathInfo.empty())
		env.set("PATH_TRANSLATED", _params.pathTranslated);
	env.set("SERVER_NAME", _params.serverName);
	env.set("SERVER_PORT", numToString(static_cast<size_t>(_params.serverPort)));
	env.set("REMOTE_ADDR", _params.remoteAddr);
	if (!_params.contentType.empty())
		env.set("CONTENT_TYPE", _params.contentType);

	if (!_params.body.empty())
		env.set("CONTENT_LENGTH", numToString(_params.body.size()));
	env.addHttpHeaders(_params.headers);

	char**	envp = env.getEnvp();
	std::string	interpreter = fromScriptDir(_params.scriptDir, _params.interpreter);
	char*		argv[3];
	argv[0] = const_cast<char*>(interpreter.c_str());
	argv[1] = const_cast<char*>(scriptArg.c_str());
	argv[2] = NULL;

	_pid = fork();
	if (_pid < 0)
	{
		close(toChild[0]);
		close(toChild[1]);
		close(fromChild[0]);
		close(fromChild[1]);
		_pid = -1;
		return false;
	}
	if (_pid == 0)
	{
		dup2(toChild[0], STDIN_FILENO);
		dup2(fromChild[1], STDOUT_FILENO);
		signal(SIGPIPE, SIG_DFL);

		for (int fd = 3; fd < 1024; ++fd)
			close(fd);
		if (!_params.scriptDir.empty() && chdir(_params.scriptDir.c_str()) != 0)
			_exit(1);
		execve(argv[0], argv, envp);
		_exit(1);
	}

	close(toChild[0]);
	close(fromChild[1]);
	_stdinFd = toChild[1];
	_stdoutFd = fromChild[0];
	fcntl(_stdinFd, F_SETFL, O_NONBLOCK);
	fcntl(_stdoutFd, F_SETFL, O_NONBLOCK);
	_startTime = time(NULL);
	_lastIo = _startTime;
	_state = RUNNING;
	if (_params.body.empty())
		closeStdin();
	return true;
}

int	CgiHandler::getStdinFd() const { return _stdinFd; }
int	CgiHandler::getStdoutFd() const { return _stdoutFd; }

void	CgiHandler::onWritable()
{
	if (_stdinFd < 0)
		return;
	ssize_t	n = write(_stdinFd, _params.body.data() + _written,
		_params.body.size() - _written);

	if (n <= 0)
	{
		closeStdin();
		return;
	}
	_written += static_cast<size_t>(n);
	_lastIo = time(NULL);
	if (_written >= _params.body.size())
		closeStdin();
}

void	CgiHandler::onReadable()
{
	if (_stdoutFd < 0)
		return;
	char	buf[READ_CHUNK];
	ssize_t	n = read(_stdoutFd, buf, sizeof(buf));

	if (n > 0)
	{
		_lastIo = time(NULL);
		_output.append(buf, static_cast<size_t>(n));
		if (_output.size() > MAX_OUTPUT)
			fail(FAILED);
	}
	else if (n == 0)
		finishOutput();
	else
		fail(FAILED);
}

void	CgiHandler::onHangup()
{
	finishOutput();
}

void	CgiHandler::reapChild()
{
	if (_reaped || _pid <= 0)
		return;
	int	status = 0;

	if (waitpid(_pid, &status, WNOHANG) == _pid)
	{
		_exitStatus = status;
		_reaped = true;
	}
}

void	CgiHandler::finishOutput()
{
	closeStdout();
	closeStdin();
	reapChild();
	_state = DONE;
}

void	CgiHandler::fail(State newState)
{
	if (_pid > 0 && !_reaped)
	{
		kill(_pid, SIGKILL);
		waitpid(_pid, &_exitStatus, 0);
		_reaped = true;
	}
	closeStdin();
	closeStdout();
	_state = newState;
}

// 504 se o script ficar _timeout segundos sem ler nem escrever nada
// (ex.: loop infinito) ou passar de MAX_TOTAL_TIME no total. Medir so o
// tempo total dava 504 em CGI que estava trabalhando: com 20 POST de 100 MB
// ao mesmo tempo (tester da 42), cada um leva ~10 s dividindo o poll.
// ">=" e nao ">": o time() conta em segundos inteiros e a conferencia e a
// cada volta do poll (ate 1 s); com ">" o 504 saia entre ~6 e ~8 s.
bool	CgiHandler::checkTimeout()
{
	if (_state != RUNNING)
		return false;
	time_t	now = time(NULL);

	if (now - _lastIo >= _timeout || now - _startTime >= MAX_TOTAL_TIME)
	{
		fail(TIMED_OUT);
		return true;
	}
	return false;
}

void	CgiHandler::abort()
{
	if (_state == RUNNING)
		fail(FAILED);
}

void	CgiHandler::closeStdin()
{
	if (_stdinFd >= 0)
	{
		close(_stdinFd);
		_stdinFd = -1;
	}
	std::string().swap(_params.body);	// o script ja recebeu tudo: devolve a memoria
}

// Recebe o corpo por swap (sem copiar). Tem que vir antes do start().
void	CgiHandler::takeBody(std::string& body)
{
	if (_state == IDLE)
		_params.body.swap(body);
}

void	CgiHandler::closeStdout()
{
	if (_stdoutFd >= 0)
	{
		close(_stdoutFd);
		_stdoutFd = -1;
	}
}

CgiHandler::State	CgiHandler::getState() const { return _state; }

bool	CgiHandler::isFinished() const
{
	return _state == DONE || _state == FAILED || _state == TIMED_OUT;
}

CgiResult	CgiHandler::getResult() const
{
	CgiResult	r;

	if (_state == TIMED_OUT)
	{
		r.statusCode = 504;
		r.statusText = "Gateway Timeout";
	}
	else if (_state == DONE)
	{
		if (!CgiOutputParser::parse(_output, r))
		{
			r = CgiResult();
			r.statusCode = 502;
			r.statusText = "Bad Gateway";
		}
	}
	else
	{
		r.statusCode = 500;
		r.statusText = "Internal Server Error";
	}
	return r;
}
