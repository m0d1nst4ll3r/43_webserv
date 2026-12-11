#include "WebServer.hpp"
#include "ClientSession.hpp"
#include "HTTPRequest.hpp"
#include "Config.hpp"
#include "LocationConfig.hpp"
#include "ServerConfig.hpp"
#include "ListenSocket.hpp"
#include "CGICall.hpp"
#include <algorithm>
#include <string>
#include <cstdio>

void	ClientSession::_processCGI()
{
	// Test whether CGI file(s) can be accessed and executed
	// This is not definitive proof that execve will succeed (files might change)
	FileStatus ret = _testFileCGI(_request->getRealTarget(), _request->getConfig()->cgiExecutable);

	if (ret == NOEXIST)
		_startResponse(404);
	else if (ret == NOPERMS || ret == ISFOLDER || ret == NOREG)
		_startResponse(403);
	else if (ret == UNKNOWNERR)
		_startResponse(500);
	else
	{
		// Swap state
		_state = WAITING_CGI;
		// Unregister epoll
		_socket.setNone();
		// Create CGICall object: it will create pipes and handle everything
		_cgiCall = new CGICall(_webServer, _serverConfig, _epoll, *this, *_request, _websiteConfig.serverName.empty() ? _socket.getIPAddress() : _websiteConfig.serverName, _parentSocket.getPort(), _socket.getClientIPAddress());
		// Let server add CGICall object to its watch list
		_webServer.addNewCGI(_cgiCall);
	}
}

// Attempt to open and read static file
// Upon success or failure, starts a response
void	ClientSession::_processGET()
{
	std::string	body;
	FileStatus	ret = _readFile(_request->getRealTarget(), body);

	// 404 Not Found
	if (ret == NOEXIST)
		_startResponse(404);
	// 403 Forbidden
	else if (ret == NOPERMS || ret == NOREG)
		_startResponse(403);
	// 500 Internal Server Error
	else if (ret == UNKNOWNERR || ret == TOOBIG)
		_startResponse(500);
	// 200 OK
	else if (ret == SUCCESS)
		_startResponse(200, _request->getRealTarget(), body);
	// Folder -> Index? AutoIndex?
	else
	{
		const LocationConfig*	config = _request->getConfig();
		// Fetch index file
		std::string				indexFile;
		if (config && !config->index.empty())
			indexFile = config->index;
		else if (!_websiteConfig.index.empty()) // /!\ The entire indexFile block is unfinished: have to prepend root path
			indexFile = _websiteConfig.index;   // /!\ The full path will have to go to internal redirect function anyway
		else
			indexFile = _serverConfig.defaultIndex;
		// Try to serve index file
		ret = _readFile(indexFile, body);
		if (ret == SUCCESS)
		{
			_startResponse(200, indexFile, body);
			return ;
		}
		// If we can't serve the index file and autoindex is on, generate autoindex page
		if (config && config->autoindex)
			_processGETAutoIndex();
		// Default to 403
		else
			_startResponse(403);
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
	// Check if deleting files is allowed by location settings
	; // TODO: NO DIRECTIVE YET IN CONFIG

	// Attempt to delete file
	FileStatus ret = SUCCESS; // TODO: Make a helper func that attempts unlink and returns FileStatus
	// 204 No Content (success)
	if (ret == SUCCESS)
		_startResponse(204);
	// 404 Not Found
	else if (ret == NOEXIST)
		_startResponse(404);
	// 403 Forbidden
	else if (ret == NOPERMS)
		_startResponse(403);
	// 500 Internal Server Error
	else
		_startResponse(500);

}

void	ClientSession::_processRequest()
{
	// Resolve location config based on target path
	const LocationConfig* 		config = _request->resolveLocation(_websiteConfig);
	// Resolve real target path based on root directive
	_request->resolveRealTarget(_websiteConfig);
	// Get allowed methods vector from config/server defaults
	std::vector<std::string>	allowedMethods(config ? config->allowedMethods : _serverConfig.defaultMethods);
	std::string					method = _request->getMethod();

	// Check if protocol version is handled by server
	if (std::find(_serverConfig.serverProtocols.begin(), _serverConfig.serverProtocols.end(), _request->getProtocol()) == _serverConfig.serverProtocols.end())
	{
		_startResponse(505);
		return;
	}

	// Handle Connection header and _closeAfterResponse flag
	// Note: this is basic and does not handle Connection header with comma separated list
	// Will change when we have _connectionTokens vector
    if ((_request->getProtocol() == "HTTP/1.1" && _request->hasHeader("connection") && _request->getHeader("connection") == "close")
        || (_request->getProtocol() == "HTTP/1.0" && (!_request->hasHeader("connection") || _request->getHeader("connection") != "keep-alive")))
        _closeAfterResponse = true;

	// Check if method is handled by server
	if (std::find(_serverConfig.serverMethods.begin(), _serverConfig.serverMethods.end(), method) == _serverConfig.serverMethods.end())
		_startResponse(501);
	// Check if location is a redirect
	else if (config && config->redirectCode)
		_startResponse(config->redirectCode, config->redirect);
	// Check if method is allowed by location
	else if (std::find(allowedMethods.begin(), allowedMethods.end(), method) == allowedMethods.end())
		_startResponse(405);
	else
	{
		// Differentiate between static and dynamic resource
		if (_request->isCGI())
			_processCGI(); // Call CGI handler function
		else if (method == "GET")
			_processGET(); // Call static GET function
		else if (method == "POST")
			_processPOST(); // Call static POST function
		else if (method == "DELETE")
			_processDELETE(); // Call static DELETE function
	}
}