#ifndef CGICALL_HPP
#define CGICALL_HPP

#include "IOChannel.hpp"
#include "Pipe.hpp"
#include <ctime>
#include <string>
#include <vector>

class HTTPRequest;
class EpollInstance;
class ServerConfig;
class WebServer;

// See THOUGHTS_CGI.md
class CGICall : public IOChannel
{
	public:

	CGICall(WebServer& webServer, const ServerConfig& serverConfig, EpollInstance& epoll, const HTTPRequest& request,
		const std::string& scriptPath, const std::string& binPath,
		const std::string& serverName, int serverPort, const std::string& clientAddr);
	~CGICall();

	virtual void	handleEvent(uint32_t events);
	virtual void	checkTimers(std::time_t now);

	// Used by ClientSession if anything happens to the connection while handling the CGI
	void	setPendingDelete();

	private:

	// Builds env from server config and request and server/client info
	std::vector<std::string>	_buildEnv(const ServerConfig& serverConfig, const HTTPRequest& request,
		const std::string& serverName, int serverPort, const std::string& clientAddr);
	std::vector<char*>			_transformToCharP(const std::vector<std::string>& vec);

	// Link to CGI process
	Pipe	_writePipe;	// write to  CGI
	Pipe	_readPipe;	// read from CGI
	// Buffers to send/recv to/from CGI process
	const std::string&	_sendBuffer; // This is the request body
	std::size_t			_sendOffset;
	std::string			_recvBuffer;
};

#endif /* CGICALL_HPP */