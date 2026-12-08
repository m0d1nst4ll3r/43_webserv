#include "CGICall.hpp"
#include "IOChannel.hpp"
#include "HTTPRequest.hpp"
#include "ServerConfig.hpp"
#include "EpollInstance.hpp"
#include "WebServer.hpp"
#include "Utils.hpp"
#include <unistd.h>
#include <stdexcept>
#include <string>
#include <algorithm>
#include <sys/epoll.h>

namespace
{
}

CGICall::CGICall(WebServer& webServer, const ServerConfig& serverConfig, EpollInstance& epoll, const HTTPRequest& request,
	const std::string& scriptPath, const std::string& binPath,
	const std::string& serverName, int serverPort, const std::string& clientAddr)
: IOChannel(serverConfig, epoll),
	_writePipe(),
	_readPipe(),
	_sendBuffer(request.getBody()),
	_sendOffset(),
	_recvBuffer()
{
	// Pipes have been created in initializer list
	// Fork
	; // Where to stock pid? haaaaaaaa
	if () // child
	{
		// Dup pipe ends to stdin/stdout
		::dup2(_writePipe.readEnd(), STDIN_FILENO);
		::dup2(_readPipe.writeEnd(), STDOUT_FILENO);
		// Build envp
		std::vector<std::string>	env = _buildEnv(serverConfig, request, serverName, serverPort, clientAddr);
		std::vector<char*>	cenv = _transformToCharP(env);
		// Build argv
		std::vector<std::string>	args;
		std::vector<char*>	cargs = _transformToCharP(args);
		if (!binPath.empty())
			args.push_back(binPath);
		args.push_back(scriptPath);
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
	// Should not need anything here
}

void	CGICall::handleEvent(uint32_t events)
{
	// EPOLLOUT = send some data over the _writePipe.writeEnd(), update _sendOffset
	// If sending is over, close the fd, unregister epoll on it, register epoll on _readPipe.readEnd()

	// EPOLLIN = recv data over the _readPipe.readEnd(), append to _recvBuffer
	// If read returns 0, we are done. Also, EPOLLRDHUP. Not sure what order though.

	// When we are done, send the _recvBuffer to CGI processing and set ourselves to be deleted
	// (cgi processing function yet to be written)
}

std::vector<std::string>	CGICall::_buildEnv(const ServerConfig& serverConfig, const HTTPRequest& request,
	const std::string& serverName, int serverPort, const std::string& clientAddr)
{
	// Set up default env vars
	std::vector<std::string>	env = serverConfig.cgiBaseEnv;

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
		env.push_back("CONTENT_LENGTH=" + _sendBuffer.size());
	if (request.hasHeader("content-type"))
		env.push_back("CONTENT_TYPE=" + request.getHeader("content-type"));

	// HTTP headers
	const std::map<std::string, std::string>&	headers = request.getHeaders();
	for (std::map<std::string, std::string>::const_iterator it = headers.begin(); it != headers.end(); ++it)
	{
		if (it->first != "content-type" && it->first != "content-length")
			env.push_back("HTTP_" + toUpper(it->first) + '=' + it->second);
	}

	return env;
}

std::vector<char*>	_transformToCharP(const std::vector<std::string>& vec)
{
	std::vector<char*>	cvec;
	for (std::vector<std::string>::const_iterator it = vec.begin(); it != vec.end(); ++it)
		cvec.push_back(const_cast<char*>(it->c_str()));
	cvec.push_back(NULL);
	return cvec;
}

void	CGICall::setPendingDelete()
{
	_pendingDelete = true;
}