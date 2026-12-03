#include "ClientSession.hpp"
#include "Config.hpp"
#include "EpollInstance.hpp"
#include "WebServer.hpp"
#include "ListenSocket.hpp"
#include "IOChannel.hpp"
#include "ClientSocket.hpp"
#include "CGICall.hpp"
#include "HTTPRequest.hpp"
#include "Utils.hpp"
#include <ctime>
#include <string>
#include <iostream>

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

// Logic:
// 0. Do recv
// 1. recv fails -> close connection, just set pendingDelete to true
// 2. recv succeeds
//		a. add to recv buffer
//		b. check request end
//		c. check size (only request if request found, all buffer if not)
//			- size too big? construct error response, go to SENDING_RESPONSE
//		d. if request ended and size not too big, go to 3, else do nothing
// 3. construct request object
//		- this might fail because of bad request -> construct error response, go to SENDING_RESPONSE
// 4. check if request asks for body, and how (content-length, or chunk ecoding)
// 5. keep reading for body, but now either wait for reading content-length or chunk encoding is not too big
// 6. once body is read fully, construct response (or do CGI call)
void	ClientSession::_handleEpollin()
{
	_recvBuffer.append(_socket.recv());

	// For now, logic is not implemented, just recv until \r\n\r\n
	try
	{
		_recvBuffer.append(_socket.recv()); // No size check yet
		if (_recvBuffer.find("\r\n\r\n") != std::string::npos) // Found end
		{ // Just construct fake response and go to SENDING state right away
			_sendBuffer.append("HTTP/1.1 200 OK\r\n");
			_sendBuffer.append("Connection: close\r\n"); // closing connection right away for simplicity
			_sendBuffer.append("Content-Type: text/plain\r\n");
			_sendBuffer.append("Content-Length: 12");
			_sendBuffer.append("\r\n\r\n");
			_sendBuffer.append("Hello world!");
			_socket.setSend();
			_state = SENDING_RESPONSE;
		}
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
		_handleEpollin();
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
	// WIP
	(void)now;
}

// WIP
void	ClientSession::processRequest()
{
	// Check if method is handled by server
	if (find(_serverConfig.serverMethods.begin(), _serverConfig.serverMethods.end(), _request->getMethod()) == _serverConfig.serverMethods.end())
		_startErrorResponse(501);
	// Check everything else c:
	else if (0 == 0)
		;
	else
		;
}

std::string	ClientSession::_getAllowedMethods(const LocationConfig* config)
{
	if (!config)
		return _serverConfig.defaultAllowedMethod;

	std::string	allowedMethods;
	for (std::vector<std::string>::const_iterator it = config->allowedMethods.begin(); it != config->allowedMethods.end(); ++it)
	{
		if (it != config->allowedMethods.begin())
			allowedMethods.append(", ");
		allowedMethods.append(*it);
	}
	return allowedMethods;
}

std::string	ClientSession::_getErrorFile(int code)
{
	std::map<int, std::string>::const_iterator	it;
	it = find(_websiteConfig.errorPages.begin(), _websiteConfig.errorPages.end(), code);
	if (it != _websiteConfig.errorPages.end())
		return it->second;
	return "";
}

// Swaps state, registers EPOLLOUT, produces error response
void	ClientSession::_startErrorResponse(int code)
{
	std::map<std::string, std::string>	headers;
	std::string							errorFile;
	std::string							body;

	// Find error file in config, if any, and read it, if possible
	errorFile = _getErrorFile(code);
	if (!errorFile.empty())
	{
		if (!readFile(errorFile, body)) // TODO make a readFile func!
			errorFile.clear();
	}

	// Add error-specific headers
	if (code == 405) // Forbidden method, Allow header
		headers["Allow"] = _getAllowedMethods(_request->getConfig());
	if (code == 429) // Rate limiting, Retry-After header
		headers["Retry-After"] = "60"; // TODO (no token bucket logic for now)

	_sendBuffer = _produceResponse(_request->getProtocol(), 501, errorFile, headers, body);
	_socket.setSend();
	_state = SENDING_RESPONSE;
}

std::string	ClientSession::_getContentType(const std::string& file)
{
	std::string	fileExt;
	size_t		dotPos = file.find_last_of('.');
	if (dotPos != std::string::npos)
		fileExt = file.substr(dotPos + 1);
	std::map<std::string, std::string>::const_iterator it = find(_serverConfig.contentTypes.begin(), _serverConfig.contentTypes.end(), fileExt);
	if (it != _serverConfig.contentTypes.end())
		return it->second;
	return _serverConfig.defaultType;
}

// Transform parameters into full string response
// Parameter <file> is needed to fetch Content-Type header
std::string	ClientSession::_produceResponse(const std::string& protocol, int code, const std::string& file, const std::map<std::string, std::string>& headers, const std::string& body)
{
	std::string	response;

	// ============== First line ==============
	// Protocol
	response.append(protocol);
	// Status code
	response.append(' ' + toString(code));
	// Description
	std::map<int, std::string>::const_iterator isit = find(_serverConfig.codeStrings.begin(), _serverConfig.codeStrings.end(), code);
	if (isit != _serverConfig.codeStrings.end())
		response.append(' ' + isit->second);
	// Newline
	response.append("\r\n");

	// ================ Headers ===============
	// Content-Type
	if (!file.empty() || !body.empty())
		response.append("Content-Type: " + _getContentType(file) + "\r\n");
	// Content-Length
	if (!body.empty())
		response.append("Content-Length: " + toString(body.size()) + "\r\n");
	// Connection
	if (_closeAfterResponse)
		response.append("Connection: close\r\n\r\n");
	// Other
	for (std::map<std::string, std::string>::const_iterator ssit = headers.begin(); ssit != headers.end(); ++ssit)
		response.append(ssit->first + ": " + ssit->second + "\r\n");
	// Newline
	response.append("\r\n");

	// ================= Body =================
	response.append(body);

	return response;
}