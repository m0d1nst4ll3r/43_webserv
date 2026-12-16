#include "ConfigParser.hpp"
#include "Config.hpp"
#include "WebServer.hpp"
#include "Color.hpp"
#include "EpollInstance.hpp"
#include "IOChannel.hpp"
#include "ListenSocket.hpp"
#include <cerrno>
#include <cstring>
#include <string>
#include <csignal>
#include <stdexcept>
#include <iostream>
#include <string>
#include <vector>

namespace
{
	volatile sig_atomic_t gServerRunning = 1;

	void	handleShutdownSignal(int sig)
	{
		(void)sig;
		gServerRunning = 0;
	}

	void	setupSigpipe()
	{
		if (std::signal(SIGPIPE, SIG_IGN) == SIG_ERR)
			throw std::runtime_error("signal failed: " + std::string(std::strerror(errno)));
	}

	void	setupShutdownSignals()
	{
		if (signal(SIGINT, handleShutdownSignal) == SIG_ERR
			|| signal(SIGTERM, handleShutdownSignal) == SIG_ERR
			|| signal(SIGQUIT, handleShutdownSignal) == SIG_ERR
			|| signal(SIGHUP, handleShutdownSignal) == SIG_ERR)
			throw std::runtime_error("signal failed: " + std::string(std::strerror(errno)));
	}
}


WebServer::WebServer(const std::string& configFile)
: _serverConfig(),
	_websiteConfigs(ConfigParser::parse(configFile, _serverConfig)),
	_epoll(),
	_ioChannels(),
	_lsocks(),
	_numClients(0),
	_listening(true),
	_returnValue(0)
{
	// Setup signals
	setupSigpipe();
	setupShutdownSignals();
}

void	WebServer::openListenSockets()
{
	// Setup listen sockets, link them to their website config
	for (std::vector<Config>::const_iterator configit = _websiteConfigs.begin(); configit != _websiteConfigs.end(); ++configit)
	{
		for (std::vector<ListenAddress>::const_iterator listenit = configit->listens.begin(); listenit != configit->listens.end(); ++listenit)
		{
			ListenSocket*	lsocket = new ListenSocket(_serverConfig, *configit, _epoll, *this, listenit->interface, listenit->port);
			_ioChannels.push_back(lsocket);
			_lsocks.push_back(lsocket);
		}
	}
}

// Clear open lsockets and csockets (and their associated CGI)
WebServer::~WebServer()
{
	for (std::vector<IOChannel*>::iterator it = _ioChannels.begin(); it != _ioChannels.end(); ++it)
		delete *it;
}

void	WebServer::run()
{
	std::cout << Color::CYAN << "Server is online" << Color::RESET << "\n";
	while (gServerRunning)
	{
		// 1. Wait
		int numSockets = _epoll.wait(_serverConfig.msServerLoopTimeout);
		// 2. Handle all events
		for (int i = 0; gServerRunning && i < numSockets; ++i)
			reinterpret_cast<IOChannel*>(_epoll[i].data.ptr)->handleEvent(_epoll[i].events);
		// 3. Check all session timers
		for (std::vector<IOChannel*>::iterator it = _ioChannels.begin(); gServerRunning && it != _ioChannels.end(); ++it)
			(*it)->checkTimers(std::time(0));
		// 4. Execute pending deletions
		for (std::vector<IOChannel*>::iterator it = _ioChannels.begin(); gServerRunning && it != _ioChannels.end();)
		{
			if ((*it)->pendingDelete())
			{
				delete *it;
				it = _ioChannels.erase(it);
			}
			else
				++it;
		}
	}
}

void	WebServer::addNewClient(IOChannel* client)
{
	_ioChannels.push_back(client);
	_numClients++;
	if (_numClients == _serverConfig.maxConnections) // Disable listen sockets
	{
		_listening = false;
		for (std::vector<ListenSocket*>::iterator it = _lsocks.begin(); it != _lsocks.end(); ++it)
				(*it)->disable();
	}
}

void	WebServer::removeClient()
{
	_numClients--;
	if (!_listening) // Re-enable listen sockets
	{
		_listening = true;
		for (std::vector<ListenSocket*>::iterator it = _lsocks.begin(); it != _lsocks.end(); ++it)
				(*it)->enable();
	}
}

void	WebServer::addNewCGI(IOChannel* cgi)
{
	_ioChannels.push_back(cgi);
}

bool	WebServer::isListening() const
{
	return _listening;
}

unsigned char	WebServer::getReturnvalue() const
{
	return _returnValue;
}

void	WebServer::setStop()
{
	gServerRunning = false;
	_returnValue = 127;
}
