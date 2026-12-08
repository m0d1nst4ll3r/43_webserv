#include "ClientSession.hpp"
#include "HTTPRequest.hpp"
#include "Config.hpp"
#include "ServerConfig.hpp"
#include <algorithm>
#include <string>
#include <cstdio>

void	ClientSession::_processCGI()
{
	// Test whether file exists/can be read/is a regular file
	// This is not definitive proof of success (file might change before execve)
	FileStatus ret = _testFile(_request->getRealTarget());

	// NOTE : TEST IF FILE IS EXECUTABLE, BUT ONLY IF LOCATION GIVES
	// NO EXECUTABLE BIN
	// AND IF IT DOES, ALSO TEST THAT THE EXECUTABLE BIN IS EXECUTABLEEE
	if (ret != SUCCESS)
	{
		if (ret == NOEXIST)
			_startResponse(404);
		else if (ret == NOPERMS || ret == ISFOLDER)
			_startResponse(403);
		else
			_startResponse(500);
	}
	else
	{
		// Swap state
		_state = WRITING_CGI;
		// Unregister epoll
		_socket.setNone();
		// Create CGICall object: it will create pipes and handle everything
		_cgiCall = new CGICall(); // Decide what the constructor takes
		; // Need to tell server this object exists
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
		_startResponse(505);
	// Check if method is handled by server
	else if (std::find(_serverConfig.serverMethods.begin(), _serverConfig.serverMethods.end(), method) == _serverConfig.serverMethods.end())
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