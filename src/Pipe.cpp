#include "Pipe.hpp"
#include <unistd.h>
#include <stdexcept>
#include <fcntl.h>
#include <cerrno>
#include <cstring>

Pipe::Pipe()
{
	int pipefd[2];

	if (::pipe(pipefd))
		throw std::runtime_error("pipe failed");
	// pipe2 is not an allowed function, thank you 42
	if (::fcntl(pipefd[0], F_SETFL, O_NONBLOCK | O_CLOEXEC)
		|| ::fcntl(pipefd[1], F_SETFL, O_NONBLOCK | O_CLOEXEC))
	{
		::close(pipefd[0]);
		::close(pipefd[1]);
		throw std::runtime_error("fcntl failed: " + std::string(std::strerror(errno)));
	}
	_readEnd = pipefd[0];
	_writeEnd = pipefd[1];
}

Pipe::~Pipe()
{
	if (_readEnd != -1)
		::close(_readEnd);
	if (_writeEnd != -1)
		::close(_writeEnd);
}

void	Pipe::closeRead()
{
	if (_readEnd != -1)
	{
		::close(_readEnd);
		_readEnd = -1;
	}
}

void	Pipe::closeWrite()
{
	if (_writeEnd != -1)
	{
		::close(_writeEnd);
		_writeEnd = -1;
	}
}