#include "CGICall.hpp"
#include "IOChannel.hpp"
#include "HTTPRequest.hpp"
#include "ServerConfig.hpp"
#include "EpollInstance.hpp"
#include "WebServer.hpp"
#include "ClientSession.hpp"
#include "Utils.hpp"
#include <unistd.h>
#include <stdexcept>
#include <string>
#include <algorithm>
#include <sys/epoll.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <stdexcept>
#include <cerrno>
#include <cstring>
#include <signal.h>

CGICall::CGICall(WebServer& webServer, const ServerConfig& serverConfig, EpollInstance& epoll,
	ClientSession& clientSession, const HTTPRequest& request,
	const std::string& serverName, int serverPort, const std::string& clientAddr)
: IOChannel(serverConfig, epoll),
	_writePipe(),
	_readPipe(),
	_pid(),
	_sendBuffer(request.getBody()),
	_sendOffset(),
	_recvBuffer(),
	_state(WRITING),
	_doneReading(false),
	_childExited(false),
	_startTime(std::time(0)),
	_clientSession(clientSession)
{
	// Pipes have been created in initializer list, set their flags
	fdAddFlags(_writePipe.writeEnd(), O_NONBLOCK, FD_CLOEXEC);
	fdAddFlags(_readPipe.readEnd(), O_NONBLOCK, FD_CLOEXEC);
	// Child assumes its pipe ends are blocking
	fdAddFlags(_writePipe.readEnd(), O_CLOEXEC, 0);
	fdAddFlags(_readPipe.writeEnd(), O_CLOEXEC, 0);
	// Fork
	_pid = ::fork();
	if (_pid == -1)
		throw std::runtime_error("fork failed: " + std::string(std::strerror(errno)));
	if (_pid == 0) // child
	{
		// Dup pipe ends to stdin/stdout
		::dup2(_writePipe.readEnd(), STDIN_FILENO);
		::dup2(_readPipe.writeEnd(), STDOUT_FILENO);
		// Fetch bin/script
		const std::string& binPath = request.getConfig()->cgiExecutable;
		const std::string& scriptPath = request.getRealTarget();
		// Build argv
		std::vector<std::string>	args;
		if (!binPath.empty())
			args.push_back(binPath);
		args.push_back(scriptPath);
		std::vector<char*>			cargs = _transformToCharP(args);
		// Build envp
		std::vector<std::string>	env = _buildEnv(serverConfig, request, serverName, serverPort, clientAddr);
		std::vector<char*>			cenv = _transformToCharP(env);
		// Try execve
		if (!binPath.empty())
			execve(binPath.c_str(), &cargs[0], &cenv[0]);
		else
			execve(scriptPath.c_str(), &cargs[0], &cenv[0]);
		// If you are here, execve failed
		webServer.setStop();
	}
	else // parent
	{
		// Close unused pipe ends
		_writePipe.closeRead();
		_readPipe.closeWrite();
		// Register read end in epoll
		_epoll.add(_writePipe.writeEnd(), this, EPOLLOUT);
	}
}

CGICall::~CGICall()
{
}

void	CGICall::checkTimers(std::time_t now)
{
	// First, check timers
	if ((_state == READING || _state == WRITING) && now - _startTime > static_cast<std::time_t>(_serverConfig.cgiExecutionTime))
	// Timed out
		_cgiError(504);
	else if (_state == TERM && now - _startTime > static_cast<std::time_t>(_serverConfig.cgiKillTime))
	// SIGTERM did not work
	{
		// Escalate to SIGKILL, reset timer
		kill(_pid, SIGKILL);
		_state = KILL;
		_startTime = std::time(0);
	}
	else if (_state == KILL && now - _startTime > static_cast<std::time_t>(_serverConfig.cgiKillWaitTime))
	// SIGKILL also did not work (extremely unlikely to ever happen)
		_pendingDelete = true; // Just give up and reap self

	// Then, check child exit state
	if (!_childExited)
	{
		int		status;
		pid_t	ret = waitpid(_pid, &status, WNOHANG);
		if (ret < 0)
		// waitpid error
		{
			// Abort and notify sister session if not done already
			if (_state == READING || _state == WRITING)
				_clientSession.notifyCGIFailure(500);
			_pendingDelete = true;
		}
		else if (ret == _pid)
		// Child exited normally
		{
			if (status == 0)
			// Status success
			{
				if (_state == READING || _state == WRITING)
				{
					_childExited = true;
					if (_doneReading)
						_cgiSuccess();
				}
				else
					_pendingDelete = true;
			}
			else
			// Status error
			{
				if (_state == READING || _state == WRITING)
					_clientSession.notifyCGIFailure(500);
				_pendingDelete = true;
			}
		}
	}
}

void	CGICall::_cgiError(int code)
{
	// Kill child
	_state = TERM;
	::kill(_pid, SIGTERM);
	// Reset timer
	_startTime = std::time(0);
	// Close both pipe ends
	_writePipe.closeWrite();
	_readPipe.closeRead();
	// Notify sister session of failure
	_clientSession.notifyCGIFailure(code);
}

void	CGICall::_cgiSuccess()
{
	// Read and child returned 0, s'all good, man
	// Communicate to sister session & reap self
	_pendingDelete = true;
	_clientSession.notifyCGISuccess(_recvBuffer);
}

void	CGICall::_writeToCGI()
{
	// Write _sendBuffer to CGI according to _sendOffset
	int ret = write(_writePipe.writeEnd(), &_sendBuffer[_sendOffset], _sendBuffer.size() - _sendOffset);
	if (ret == -1)
		_cgiError(500); // Write failure => 500
	else
	{
		_sendOffset += ret; // Move write head
		// If done writing, move to reading
		if (_sendOffset == _sendBuffer.size())
		{
			_state = READING;
			_writePipe.closeWrite(); // Epoll automatically deletes fd
			_epoll.add(_readPipe.readEnd(), this, EPOLLIN);
		}
	}
}

void	CGICall::_readFromCGI()
{
	const size_t	bufsize = 16384;
	char			buf[bufsize];
	ssize_t			ret;

	ret = ::read(_readPipe.readEnd(), buf, bufsize);
	if (ret == -1)
		_cgiError(500); // Read failure => 500
	else if (ret == 0)
	{
		_doneReading = true;
		_readPipe.closeRead(); // Epoll automatically deletes fd
		if (_childExited)
			_cgiSuccess();
	}
	else if (_recvBuffer.size() + ret > _serverConfig.cgiResponseMaxLength)
		_cgiError(502); // CGI response too long => 502
	else
		_recvBuffer.append(buf, ret);
}

void	CGICall::handleEvent(uint32_t events)
{
	// EPOLLERR always causes an error
	// EPOLLHUP is acceptable if reading (child end of the pipe was closed)
	if (events & EPOLLERR || (_state == WRITING && events & EPOLLHUP))
		_cgiError(500);
	// EPOLLOUT only comes in when writing
	else if (events & EPOLLOUT && _state == WRITING)
		_writeToCGI();
	// EPOLLIN only comes in when reading
	else if (events & (EPOLLIN | EPOLLHUP) && _state == READING)
		_readFromCGI();
}

std::vector<std::string>	CGICall::_buildEnv(const ServerConfig& serverConfig, const HTTPRequest& request,
	const std::string& serverName, int serverPort, const std::string& clientAddr)
{
	// Set up default env vars
	std::vector<std::string>	env(serverConfig.cgiBaseEnv);

	// Special env vars
	env.push_back("GATEWAY_INTERFACE=CGI/1.1");
	env.push_back("SERVER_SOFTWARE=" + serverConfig.serverSoftware);
	env.push_back("SERVER_PROTOCOL=" + request.getProtocol());
	env.push_back("REQUEST_METHOD=" + request.getMethod());
	env.push_back("QUERY_STRING=" + request.getQuery());
	env.push_back("SCRIPT_NAME=" + request.getTarget());
	env.push_back("SERVER_NAME=" + serverName);
	env.push_back("SERVER_PORT=" + toString(serverPort));
	env.push_back("REMOTE_ADDR=" + clientAddr);

	// Special headers
	if (!_sendBuffer.empty())
		env.push_back("CONTENT_LENGTH=" + toString(_sendBuffer.size()));
	if (request.hasHeader("content-type"))
		env.push_back("CONTENT_TYPE=" + request.getHeader("content-type"));

	// HTTP headers
	const std::map<std::string, std::string>&	headers = request.getHeaders();
	for (std::map<std::string, std::string>::const_iterator it = headers.begin(); it != headers.end(); ++it)
	{
		if (it->first != "content-type" && it->first != "content-length")
		{
			std::string	name = "HTTP_" + toUpper(it->first);
			std::replace(name.begin() + 5, name.end(), '-', '_');
			env.push_back(name + '=' + it->second);
		}
	}

	return env;
}

std::vector<char*>	CGICall::_transformToCharP(const std::vector<std::string>& vec)
{
	std::vector<char*>	cvec;
	for (std::vector<std::string>::const_iterator it = vec.begin(); it != vec.end(); ++it)
		cvec.push_back(const_cast<char*>(it->c_str()));
	cvec.push_back(NULL);
	return cvec;
}

void	CGICall::emergencyStop()
{
	if (_state == READING || _state == WRITING)
	{
		// Kill child
		_state = TERM;
		::kill(_pid, SIGTERM);
		// Reset timer
		_startTime = std::time(0);
		// Close both pipe ends
		_writePipe.closeWrite();
		_readPipe.closeRead();
	}
	// Else, already shutting child down
}
