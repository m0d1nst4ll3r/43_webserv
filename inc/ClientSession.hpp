#ifndef CLIENTSESSION_HPP
#define CLIENTSESSION_HPP

#include "ServerConfig.hpp"
#include "Config.hpp"
#include "EpollInstance.hpp"
#include "WebServer.hpp"
#include "ListenSocket.hpp"
#include "IOChannel.hpp"
#include "ClientSocket.hpp"
#include "CGICall.hpp"
#include "HTTPRequest.hpp"
#include "HTTPResponse.hpp"
#include <ctime>
#include <deque>
#include <stdint.h>

class ClientSocket;

typedef enum e_state
{
	READING_REQUEST,
	READING_BODY,
	READING_CHUNK_SIZE,
	READING_CHUNK_DATA,
	READING_CHUNK_CRLF,
	READING_CHUNK_TRAILERS,
	WRITING_CGI,
	READING_CGI,
	SENDING_RESPONSE
} ClientSessionState;

// Incomplete class - WIP
//
// Contains all info pertaining to a client session
//	Objects:
// - The client session socket through which data is received and sent
//		- The socket also contains info about client identity (their address)
//		- This is useful for passing client address to CGI, logging, and rate limiting
// - Website config information: what website does this session belong to (which config to use)
// - Server config information
// - The CGI object representing the CGI call, if any
// - The Request object representing the last received request, if any
// - The Response object representing the response being sent, if any
//
//	Integral types:
// - A recv buffer
// - A send buffer
// - A send offset
// - The session's state
//		- A session is either reading a request, writing to a CGI, reading from a CGI, or sending a response
// - The session's last activity, so server can routinely cull inactive sessions
class ClientSession : public IOChannel
{
	public:

	ClientSession(const ServerConfig& serverConfig, const Config& websiteConfig, EpollInstance& epoll, WebServer& webServer, ListenSocket& lsock);
	~ClientSession();

	// Getter
	int getFd() const;
	bool popParsedRequest(HTTPRequest& request);

	// IOChannel interface
	virtual void	handleEvent(uint32_t events);
	virtual void	checkTimers(std::time_t now);

	private:

	void	_handleEpollin();
	void	_handleEpollout();
	void	_startErrorResponse(int code, std::string reason, std::string body);
	void	_processBufferedRequests();
	bool	_processRequestHeaders();
	bool	_processRequestBody();
	bool	_processChunkSize();
	bool	_processChunkData();
	bool	_processChunkCRLF();
	bool	_processChunkTrailers();
	void	_queueCompletedRequest();
	void	_compactRecvBuffer();
	bool	_check_size_recv(std::size_t separator);



	std::size_t	_currentChunkSize;
	std::size_t	_currentChunkRead;

	WebServer&			_webServer;
	ClientSocket		_socket;
	CGICall*			_cgiCall;
	HTTPRequest*		_request;
	HTTPResponse*		_response;
	std::string			_recvBuffer;
	std::size_t			_recvOffset;
	std::deque<HTTPRequest>	_parsedRequests;
	std::string			_sendBuffer;
	size_t				_sendOffset;
	ClientSessionState	_state;
	std::time_t			_lastActivity;
	size_t				_expectedBodyLength;
};

#endif /* CLIENTSESSION_HPP */