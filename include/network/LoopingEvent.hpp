#ifndef LOOPINGEVENT_HPP
#define LOOPINGEVENT_HPP

#include <vector>
#include <map>
#include <poll.h>
#include <cstddef>

/*
** Encapsula o único poll() do programa e o vetor de fds
*/
class LoopingEvent
{
	public:
		/*
		** Evento pronto (cliente, listener ou pipe do cgi).
		*/
		struct FdEvent
		{
			int		_fd;			//-1 -> ignora no looping
			bool	_readable;		// ler -> pollin
			bool	_writable;		// escrever -> pollout
			bool	_error;			// POLLERR, POLLHUP ou POLLNVAL
		};

		
		void	addFdPoll(int fd, short event = POLLIN);
		void	setPollIn(int, bool);
		void	setPollOut(int, bool);
		void	removeFd(int);

		int							wait(int timeoutMs);
		const std::vector<FdEvent>&	getReady() const;

		LoopingEvent();
		~LoopingEvent();

	private:
		std::vector<struct pollfd>				_pollFds;
		std::vector<LoopingEvent::FdEvent>		_ready;
		
		int		findIndex(int) const;
		void	setEvent(int, short, bool);

		LoopingEvent(const LoopingEvent&);
		LoopingEvent&	operator=(const LoopingEvent&);
};

#endif