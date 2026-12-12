#ifndef IOCHANNEL_HPP
#define IOCHANNEL_HPP

#include <stdint.h>
#include <ctime>

class EpollInstance;
class ServerConfig;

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

	IOChannel(const ServerConfig& serverConfig, EpollInstance& epoll);

	const ServerConfig&	_serverConfig;
	EpollInstance&		_epoll;
	bool				_pendingDelete;

	private :

	// IOChannel objects cannot be copied
	IOChannel(const IOChannel&);
	IOChannel& operator=(const IOChannel&);
};

#endif /* IOCHANNEL_HPP */
