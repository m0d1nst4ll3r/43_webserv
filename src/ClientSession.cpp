#include "ClientSession.hpp"
#include "Config.hpp"
#include "EpollInstance.hpp"
#include "WebServer.hpp"
#include "ListenSocket.hpp"
#include "IOChannel.hpp"
#include "ClientSocket.hpp"
#include "CGICall.hpp"
#include "HTTPRequest.hpp"
#include "HTTPRequestParser.hpp"
#include "HTTPResponse.hpp"
#include <ctime>
#include <string>
#include <iostream>
#include <limits>
#include <stdexcept>

// WIP - No WebsiteConfig class yet
ClientSession::ClientSession(const ServerConfig& serverConfig, const Config& websiteConfig, EpollInstance& epoll, WebServer& webServer, ListenSocket& lsock)
: IOChannel(serverConfig, websiteConfig, epoll),
	_currentChunkSize(),
	_currentChunkRead(),
	_webServer(webServer),
	_socket(epoll, *this, lsock),
	_cgiCall(0),
	_request(0),
	_response(0),
	_recvBuffer(),
	_recvOffset(0),
	_parsedRequests(),
	_sendBuffer(),
	_sendOffset(0),
	_state(READING_REQUEST),
	_lastActivity(std::time(0)),
	_expectedBodyLength(0)
{
	_webServer.addNewClient(this);
}

ClientSession::~ClientSession()
{
	_webServer.removeClient();
	if (_cgiCall)
		delete _cgiCall;
	if (_request)
		delete _request;
	if (_response)
		delete _response;
}

int	ClientSession::getFd() const
{
	return _socket.getFd();
}

bool	ClientSession::popParsedRequest(HTTPRequest& request)
{
	if (_parsedRequests.empty())
		return false;

	request = _parsedRequests.front();
	_parsedRequests.pop_front();
	return true;
}

// Parses complete requests from the receive buffer and queues them for later handling.
// Incomplete requests remain buffered until more data arrives.

void	ClientSession::_handleEpollin()
{
	try
	{
		ClientSocket::ReceiveResult result = _socket.recv();

		if (result.status == ClientSocket::RECEIVE_DATA)
		{
			_recvBuffer.append(result.data);
			_lastActivity = std::time(0);
			_processBufferedRequests();
		}	
		else if (result.status == ClientSocket::RECEIVE_CLOSED)
			_pendingDelete = true;
		else if (result.status == ClientSocket::RECEIVE_ERROR)
			_pendingDelete = true;
	}
	catch(const std::exception& e)
	{ // Just close connection for now, and log
		std::cout << "ClientSession EPOLLIN: " << e.what() << "\n";
		_pendingDelete = true;
	}
}

// WIP Note: should change strings to vector<char> to handle null bytes (what if we receive a binary with POST?)
void	ClientSession::_handleEpollout()
{
	try
	{
		_sendOffset += _socket.send(_sendBuffer.c_str() + _sendOffset, _sendBuffer.size() - _sendOffset);
		if (_sendOffset == _sendBuffer.size()) // all sent, close (for now)
			_pendingDelete = true;
	}
	catch(const std::exception& e)
	{ // Just close connection for now, and log
		std::cout << "ClientSession EPOLLOUT: " << e.what() << "\n";
		_pendingDelete = true;
	}
	
}

// ListenSocket event handler:
//
// - EPOLLERR		Connection close -> set pendingDelete
// - EPOLLHUP		-
// - EPOLLRDHUP		/ (WIP)
// - EPOLLIN		/
// - EPOLLOUT		/
void	ClientSession::handleEvent(uint32_t events)
{
	if (events & EPOLLIN)
	{
		if (_state == READING_REQUEST || _state == READING_BODY
			|| _state == READING_CHUNK_SIZE || _state == READING_CHUNK_DATA
			|| _state == READING_CHUNK_TRAILERS || _state == READING_CHUNK_CRLF)
			_handleEpollin();
	}
	else if (events & EPOLLOUT)
		_handleEpollout();
	else
	{
		std::cout << "Connection closed\n"; // Logging for debug, for now
		_pendingDelete = true;
	}
}

void	ClientSession::checkTimers(std::time_t now)
{
	unsigned long	timeout;
	bool readingBody;

    readingBody =
        _state == READING_BODY
        || _state == READING_CHUNK_SIZE
        || _state == READING_CHUNK_DATA
        || _state == READING_CHUNK_CRLF
        || _state == READING_CHUNK_TRAILERS;

	if (_state == READING_REQUEST)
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
		_startErrorResponse(
			408,
			"Request Timeout",
			"Request timed out.\n"
		);
	}
	else
		_pendingDelete = true;
}

void	ClientSession::_startErrorResponse(int code, std::string reason, std::string body)
{
	if (_response)
	{
		delete _response;
		_response = 0;
	}

	_lastActivity = std::time(0);
	_response = new HTTPResponse(code);
	_response->setStatusCode(code);
	_response->setReasonPhrase(reason);
	_response->setHeader("Content-Type", "text/plain");
	_response->setBody(body);

	_sendBuffer = _response->toString();
	_sendOffset = 0;
	_state = SENDING_RESPONSE;
	_socket.setSend();
}

bool ClientSession::_check_size_recv(std::size_t separator)
{
	std::size_t	firstLineEnd = _recvBuffer.find("\r\n", _recvOffset);
	std::size_t	headerSize;

	if (firstLineEnd == std::string::npos)
	{
		if (_recvBuffer.size() - _recvOffset > _serverConfig.requestLineMaxLength)
		{
			_startErrorResponse(414, "Request line Too Large", "Request line too large.\n");
			return false;
		}
	}
	else if (firstLineEnd - _recvOffset > _serverConfig.requestLineMaxLength)
	{
		_startErrorResponse(414, "Request line Too Large", "Request line too large.\n");
		return false;
	}

	if (separator == std::string::npos)
	{
		if (_recvBuffer.size() - _recvOffset > _serverConfig.requestHeaderMaxLength)
		{
			_startErrorResponse(431, "Request Header Fields Too Large", "Request headers too large.\n");
			return false;
		}
		return false;
	}
	headerSize = separator + 4 - _recvOffset;
	if (headerSize > _serverConfig.requestHeaderMaxLength)
	{
		_startErrorResponse(431, "Request Header Fields Too Large", "Request headers too large.\n");
		return false;
	}

	return true;
}

void	ClientSession::_processBufferedRequests()
{
	while (true)
	{
		bool canContinue;

		switch (_state)
		{
			case READING_REQUEST:
				canContinue = _processRequestHeaders();
				break;
			case READING_BODY:
				canContinue = _processRequestBody();
				break;
			case READING_CHUNK_SIZE:
				canContinue = _processChunkSize();
				break;
			case READING_CHUNK_DATA:
				canContinue = _processChunkData();
				break;
			case READING_CHUNK_CRLF:
				canContinue = _processChunkCRLF();
				break;
			case READING_CHUNK_TRAILERS:
				canContinue = _processChunkTrailers();
				break;
			default:
				return;
		}
		if (!canContinue)
		{
			_compactRecvBuffer();
			return;
		}
	}
}

bool	ClientSession::_processRequestHeaders()
{
	std::size_t separator = _recvBuffer.find("\r\n\r\n", _recvOffset);

	if (!_check_size_recv(separator))
		return false;

	try
	{
		std::string headers = _recvBuffer.substr(_recvOffset, separator - _recvOffset);
		_recvOffset = separator + 4;
		_request = new HTTPRequest(HTTPRequestParser::request_parser(headers));

		if (_request->hasHeader("transfer-encoding"))
		{
			if (_request->getHeader("transfer-encoding") != "chunked")
				throw std::runtime_error("Invalid Transfer-Encoding.");
			_state = READING_CHUNK_SIZE;
		}
		else if (_request->hasHeader("content-length"))
		{
			const std::string& value = _request->getHeader("content-length");
			std::size_t length = 0;

			if (value.empty())
				throw std::runtime_error("Invalid Content-Length.");
			for (std::size_t i = 0; i < value.size(); ++i)
			{
				if (value[i] < '0' || value[i] > '9')
					throw std::runtime_error("Invalid Content-Length.");
				std::size_t digit = value[i] - '0';
				if (length > (std::numeric_limits<std::size_t>::max() - digit) / 10)
					throw std::runtime_error("Invalid Content-Length.");
				length = length * 10 + digit;
			}
			if (length > _serverConfig.requestBodyMaxLength || length > _websiteConfig.maxBodySize)
			{
				_startErrorResponse(
					413,
					"Payload Too Large",
					"Request body too large.\n"
				);
				return false;
			}
			_expectedBodyLength = length;
			if (length == 0)
				_queueCompletedRequest();
			else
				_state = READING_BODY;
		}
		else
			_queueCompletedRequest();
	}
	catch (const std::exception&)
	{
		_startErrorResponse(400, "Bad Request", "Malformed request.\n");
		return false;
	}
	return true;
}

bool	ClientSession::_processRequestBody()
{
	std::size_t remaining = _expectedBodyLength - _request->getBody().size();
	std::size_t available = _recvBuffer.size() - _recvOffset;
	std::size_t toCopy = available < remaining ? available : remaining;

	if (toCopy > 0)
	{
		_request->appendBody(_recvBuffer.substr(_recvOffset, toCopy));
		_recvOffset += toCopy;
	}
	if (_request->getBody().size() < _expectedBodyLength)
		return false;
	_queueCompletedRequest();
	return true;
}

bool	ClientSession::_processChunkSize()
{
	std::size_t lineEnd = _recvBuffer.find("\r\n", _recvOffset);

	if (lineEnd == std::string::npos)
		return false;

	std::string sizeLine = _recvBuffer.substr(_recvOffset, lineEnd - _recvOffset);
	std::size_t extension = sizeLine.find(';');
	if (extension != std::string::npos)
		sizeLine.erase(extension);
	if (sizeLine.empty())
	{
		_startErrorResponse(400, "Bad Request", "Malformed chunked body.\n");
		return false;
	}

	_currentChunkSize = 0;
	for (std::size_t i = 0; i < sizeLine.size(); ++i)
	{
		unsigned char c = static_cast<unsigned char>(sizeLine[i]);
		std::size_t digit;
		if (c >= '0' && c <= '9')
			digit = c - '0';
		else if (c >= 'a' && c <= 'f')
			digit = c - 'a' + 10;
		else if (c >= 'A' && c <= 'F')
			digit = c - 'A' + 10;
		else
		{
			_startErrorResponse(400, "Bad Request", "Malformed chunked body.\n");
			return false;
		}
		if (_currentChunkSize >
			(std::numeric_limits<std::size_t>::max() - digit) / 16)
		{
			_startErrorResponse(400, "Bad Request", "Malformed chunked body.\n");
			return false;
		}
		_currentChunkSize = _currentChunkSize * 16 + digit;
	}
	_recvOffset = lineEnd + 2;
	_currentChunkRead = 0;
	_state = _currentChunkSize == 0
		? READING_CHUNK_TRAILERS
		: READING_CHUNK_DATA;
	return true;
}

bool	ClientSession::_processChunkData()
{
	std::size_t remaining = _currentChunkSize - _currentChunkRead;
	std::size_t available = _recvBuffer.size() - _recvOffset;
	std::size_t toCopy = available < remaining ? available : remaining;

	if (toCopy > 0)
	{
		_request->appendBody(_recvBuffer.substr(_recvOffset, toCopy));
		_recvOffset += toCopy;
		_currentChunkRead += toCopy;
	}
	if (_request->getBody().size() > _serverConfig.requestBodyMaxLength
		|| _request->getBody().size() > _websiteConfig.maxBodySize)
	{
		_startErrorResponse(
			413,
			"Payload Too Large",
			"Request body too large.\n"
		);
		return false;
	}
	if (_currentChunkRead < _currentChunkSize)
		return false;
	_state = READING_CHUNK_CRLF;
	return true;
}

bool	ClientSession::_processChunkCRLF()
{
	if (_recvBuffer.size() - _recvOffset < 2)
		return false;
	if (_recvBuffer.compare(_recvOffset, 2, "\r\n") != 0)
	{
		_startErrorResponse(400, "Bad Request", "Malformed chunked body.\n");
		return false;
	}
	_recvOffset += 2;
	_state = READING_CHUNK_SIZE;
	return true;
}

bool	ClientSession::_processChunkTrailers()
{
	std::size_t lineEnd = _recvBuffer.find("\r\n", _recvOffset);

	if (lineEnd == std::string::npos)
		return false;
	if (lineEnd == _recvOffset)
	{
		_recvOffset += 2;
		_queueCompletedRequest();
		return true;
	}
	_recvOffset = lineEnd + 2;
	return true;
}

// Once the request is complete, we push it to _parseRequests, and reinitialize the reading.
void	ClientSession::_queueCompletedRequest()
{
	_parsedRequests.push_back(*_request);
	delete _request;
	_request = 0;
	_expectedBodyLength = 0;
	_currentChunkSize = 0;
	_currentChunkRead = 0;
	_state = READING_REQUEST;
}


// Erasing consumed data + initializing offset at 0.
void	ClientSession::_compactRecvBuffer()
{
	if (_recvOffset == 0)
		return;
	_recvBuffer.erase(0, _recvOffset);
	_recvOffset = 0;
}
