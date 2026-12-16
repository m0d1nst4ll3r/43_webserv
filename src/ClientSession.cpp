#include "ClientSession.hpp"
#include "HTTPRequest.hpp"
#include "WebServer.hpp"
#include "CGICall.hpp"
#include <ctime>

// WIP - No WebsiteConfig class yet
ClientSession::ClientSession(const ServerConfig& serverConfig, const Config& websiteConfig, EpollInstance& epoll, WebServer& webServer, ListenSocket& lsock)
: IOChannel(serverConfig, epoll),
	_currentChunkSize(),
	_currentChunkRead(),
	_recvOffset(0),
	_expectedBodyLength(0),
	_webServer(webServer),
	_websiteConfig(websiteConfig),
	_socket(epoll, *this, lsock),
	_parentSocket(lsock),
	_cgiCall(0),
	_request(0),
	_originMethod(),
	_recvBuffer(),
	_sendBuffer(),
	_sendOffset(0),
	_state(WAITING),
	_lastActivity(std::time(0)),
	_keepAlive(true),
	_recurseLevel(0)
{
	_webServer.addNewClient(this);
}

ClientSession::~ClientSession()
{
	_webServer.removeClient();
	if (_request)
		delete _request;
	if (_cgiCall)
	{
		_cgiCall->emergencyStop();
		_cgiCall = 0;
	}
}

int	ClientSession::getFd() const
{
	return _socket.getFd();
}

void	ClientSession::checkTimers(std::time_t now)
{
	unsigned long	timeout;
	bool			readingBody;

    readingBody =
        _state == READING_BODY
        || _state == READING_CHUNK_SIZE
        || _state == READING_CHUNK_DATA
        || _state == READING_CHUNK_CRLF
        || _state == READING_CHUNK_TRAILERS;

	if (_state == WAITING)
		timeout = _serverConfig.keepAliveTime;
	else if (_state == READING_REQUEST)
		timeout = _serverConfig.requestHeaderTime;
	else if (readingBody)
		timeout = _serverConfig.requestBodyTime;
	else if (_state == SENDING_RESPONSE)
		timeout = _serverConfig.responseTime;
	else
		return;

	if (now - _lastActivity < static_cast<std::time_t>(timeout))
		return;

	if (_state == READING_REQUEST || readingBody)
	{
		_keepAlive = false;
		_startResponse(408);
	}
	else
		_pendingDelete = true;
}
