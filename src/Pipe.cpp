#include "Pipe.hpp"
#include <unistd.h>
#include <stdexcept>
#include <fcntl.h>
#include <cerrno>
#include <cstring>

Pipe::Pipe()
{
	int pipefd[2];

	// pipe2 is not an allowed function, thank you 42
	if (::pipe(pipefd))
		throw std::runtime_error("pipe failed");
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

int	Pipe::readEnd()
{
	return _readEnd;
}

int	Pipe::writeEnd()
{
	return _writeEnd;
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
