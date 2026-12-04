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
#include "FileDescriptor.hpp"
#include <ctime>
#include <string>
#include <iostream>
#include <fcntl.h>
#include <cerrno>
#include <sys/stat.h>
#include <unistd.h>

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

void	ClientSession::_processCGI()
{
}

void	ClientSession::_processGETAutoIndex()
{
}

// Attempt to open and read static file
// Upon success or failure, starts a response
void	ClientSession::_processGET()
{
	std::string	body;
	std::string	root = _request->getRoot();
	ReadStatus	ret;

	// WE NEED TO SEARCH FOR INDEX FILE, IF CONFIGURED
	// WE ALSO CANT JUST APPEND REQUEST TARGET TO ROOT
	// IT'S MORE COMPLICATED
	if (root.empty())
		root = _websiteConfig.root;
	ret = _readFile(root + _request->getTarget(), body);
	if (ret == NOEXIST)
		_startResponse(404);
	else if (ret == NOPERMS || NOREG)
		_startResponse(403);
	else if (ret == TOOBIG || ret == UNKNOWNERR)
		_startResponse(500);
	else
	{
		if (ret == ISFOLDER && _request->isAutoIndex())
			_processGETAutoIndex();
		else
			_startResponse(200, _request->getTarget());
	}
}

// Attempt to open and write static file
// Upon success or failure, starts a response
void	ClientSession::_processPOST()
{
}

// Attempt to unlink static file
// Upon success or failure, starts a response
void	ClientSession::_processDELETE()
{
}

void	ClientSession::processRequest()
{
	// Resolve location config based on target path
	_request->resolveLocation(_websiteConfig);
	std::vector<std::string>	allowedMethods(_request->getConfig() ? _request->getConfig()->allowedMethods : _serverConfig.defaultMethods);
	std::string					method = _request->getMethod();
	// Check if protocol version is handled by server
	if (find(_serverConfig.serverProtocols.begin(), _serverConfig.serverProtocols.end(), _request->getProtocol()) == _serverConfig.serverProtocols.end())
		_startResponse(505);
	// Check if method is handled by server
	else if (find(_serverConfig.serverMethods.begin(), _serverConfig.serverMethods.end(), method) == _serverConfig.serverMethods.end())
		_startResponse(501);
	// Check if method is allowed by location
	else if (find(allowedMethods.begin(), allowedMethods.end(), method) == allowedMethods.end())
		_startResponse(405);
	else
	{
		// Differentiate between static and dynamic resource
		if (_request->isCGI())
			; // Call CGI handler function
		else if (method == "GET")
			; // Call static GET function
		else if (method == "POST")
			; // Call static POST function
		else if (method == "DELETE")
			; // Call static DELETE function
	}
}

ReadStatus	ClientSession::_testFile(FileDescriptor& file)
{
	struct stat info;
	if (fstat(file.fd, &info))
		return UNKNOWNERR;
	if (S_ISDIR(info.st_mode))
		return ISFOLDER;
	if (!S_ISREG(info.st_mode))
		return NOREG;
	if (info.st_size > _serverConfig.fileMaxLength)
		return TOOBIG;
	return SUCCESS;
}

ReadStatus	ClientSession::_readFile(const std::string& filepath, std::string& buf)
{
	buf.clear();

	// Open file
	FileDescriptor file(open(filepath.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC));

	// Open errors
	if (file.fd == -1)
	{
		if (errno == EACCES || errno == EPERM)
			return NOPERMS;
		if (errno == ENOENT || errno == ENOTDIR)
			return NOEXIST;
		return UNKNOWNERR;
	}

	// Stat errors
	ReadStatus	ret = _testFile(file);
	if (ret != SUCCESS)
		return ret;

	// Read file
	const size_t	bufsize = 16384; // 16 kiB
	char			cbuf[bufsize];
	ssize_t			readret;

	while (1)
	{
		readret = read(file.fd, cbuf, bufsize);
		if (readret == 0)
			return SUCCESS;
		if (readret == -1)
		{
			buf.clear();
			return UNKNOWNERR;
		}
		if (buf.size() + readret > _serverConfig.fileMaxLength)
		{
			buf.clear();
			return TOOBIG;
		}
		buf.append(cbuf, readret);
	}
}

std::string	ClientSession::_getAllowedMethods(const LocationConfig* config)
{
	std::vector<std::string>	allowedMethodsLst = config ? config->allowedMethods : _serverConfig.defaultMethods;
	std::string					allowedMethodsStr;

	for (std::vector<std::string>::const_iterator it = allowedMethodsLst.begin(); it != allowedMethodsLst.end(); ++it)
	{
		if (it != allowedMethodsLst.begin())
			allowedMethodsStr.append(", ");
		allowedMethodsStr.append(*it);
	}
	return allowedMethodsStr;
}

std::string	ClientSession::_getErrorFile(int code)
{
	std::map<int, std::string>::const_iterator	it;
	it = find(_websiteConfig.errorPages.begin(), _websiteConfig.errorPages.end(), code);
	if (it != _websiteConfig.errorPages.end())
		return it->second;
	return "";
}

// Swaps state, registers EPOLLOUT, adds headers
// A target value can be provided (for POST, redirect response)
// Body can be provided (for GET response)
void	ClientSession::_startResponse(int code, const std::string& target, std::string body)
{
	std::map<std::string, std::string>	headers;
	std::string							file;

	// Error specific operations 4XX 5XX
	if (code / 100 == 4 || code / 100 == 5)
	{
		// Find error file in config, if any, and read it, if possible
		file = _getErrorFile(code);
		if (!file.empty())
		{
			ReadStatus	ret = _readFile(file, body);
			// Ignore read errors, continue with current error
			if (ret != SUCCESS)
				file.clear();
		}

		// Add error-specific headers
		if (code == 405) // Forbidden method, Allow header
			headers["Allow"] = _getAllowedMethods(_request->getConfig());
		if (code == 429) // Rate limiting, Retry-After header
			headers["Retry-After"] = "60"; // TODO (no token bucket logic for now)
	}

	// Add redirect header for 3XX and 201
	if (code / 100 == 3 || code == 201)
	headers["Location"] = target;

	// Communicate source file name for GET 200 response Content-Type
	if (code == 200 && body.size())
		file = target;

	_sendBuffer = _produceResponse(_request->getProtocol(), code, file, headers, body);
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
	if (code / 100 != 1 && code != 204) // Header is forbidden for 1XX and 204 responses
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