#ifndef WEBSERVER_HPP
#define WEBSERVER_HPP

#include "ServerConfig.hpp"
#include "EpollInstance.hpp"
#include "IOChannel.hpp"
#include <string>
#include <vector>

class ListenSocket;
class Config;
class ListenSocket;

class WebServer
{
	public:

	WebServer(const std::string& configFile);
	~WebServer();

	// Additional action required at init
	void	openListenSockets();

	// Run server loop
	void	run();

	void	addNewClient(IOChannel* client);
	void	removeClient();
	void	addNewCGI(IOChannel* cgi);

	// Getter
	bool			isListening() const;
	unsigned char	getReturnvalue() const;

	// Used in case of CGI child failure
	void	setStop();

	private:

	// WebServer object cannot be copied
	WebServer(const WebServer&);
	WebServer& operator=(const WebServer&);

	const ServerConfig				_serverConfig;
	const std::vector<Config>		_websiteConfigs;
	EpollInstance					_epoll;
	std::vector<IOChannel*>			_ioChannels;
	std::vector<ListenSocket*>		_lsocks;
	unsigned int					_numClients;
	bool							_listening;
	unsigned char					_returnValue;
};

#endif /* WEBSERVER_HPP */
