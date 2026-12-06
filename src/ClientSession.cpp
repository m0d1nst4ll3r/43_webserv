#include "ClientSession.hpp"
#include "WebServer.hpp"
#include <ctime>

// WIP - No WebsiteConfig class yet
ClientSession::ClientSession(const ServerConfig& serverConfig, const Config& websiteConfig, EpollInstance& epoll, WebServer& webServer, ListenSocket& lsock)
: IOChannel(serverConfig, websiteConfig, epoll),
	_webServer(webServer),
	_socket(epoll, *this, lsock),
	_cgiCall(0),
	_request(0),
	_recvBuffer(),
	_sendBuffer(),
	_sendOffset(0),
	_state(READING_REQUEST),
	_lastActivity(std::time(0)),
	_keepAlive(true),
	_closeAfterResponse(false)
{
	_webServer.addNewClient(this);
}

ClientSession::~ClientSession()
{
	_webServer.removeClient();
	if (_request)
		delete _request;
}

int	ClientSession::getFd() const
{
	return _socket.getFd();
}

void	ClientSession::checkTimers(std::time_t now)
{
	// WIP
	(void)now;
}