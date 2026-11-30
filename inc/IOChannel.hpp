#ifndef IOCHANNEL_HPP
#define IOCHANNEL_HPP

#include "EpollInstance.hpp"
#include "ServerConfig.hpp"
#include "Config.hpp"
#include <ctime>
#include <stdint.h>

// Interface class for ListenSocket, ClientSession, CGICall
//
// Exposes methods used by WebServer orchestrator, notably to handle epoll events
//  and check if object needs to be deleted.

class IOChannel
{
	public:

	virtual ~IOChannel();

	virtual void	handleEvent(uint32_t events) = 0;
	virtual void	checkTimers(std::time_t now) = 0;
	bool			pendingDelete() const;

	protected:

	IOChannel(const ServerConfig& serverConfig, const Config& websiteConfig, EpollInstance& epoll);

	const ServerConfig&	_serverConfig;
	const Config&		_websiteConfig;
	EpollInstance&		_epoll;
	bool				_pendingDelete;

	private :

	// IOChannel objects cannot be copied
	IOChannel(const IOChannel&);
	IOChannel& operator=(const IOChannel&);
};

#endif /* IOCHANNEL_HPP */