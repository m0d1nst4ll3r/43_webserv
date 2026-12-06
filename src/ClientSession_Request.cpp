#include "ClientSession.hpp"
#include "HTTPRequest.hpp"
#include "Config.hpp"
#include "ServerConfig.hpp"
#include <algorithm>
#include <string>

void	ClientSession::_processCGI()
{
}

// Attempt to open and read static file
// Upon success or failure, starts a response
void	ClientSession::_processGET()
{
	// 1. Open the file RDONLY (and get a fd) -> 404 or 403
	// 2. Is it a directory?
	// Yes
	// 3. Is there an index file we can fully read? -> 200 (serve it)
	// 4. Is autoindex on? -> 200 (serve it)
	// -> 403
	// No
	// 3. Can we fully read file? -> 200 (serve it)
	// -> 500

	std::string	body;
	ReadStatus	ret = _readFile(_request->getRealTarget(), body);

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
		std::string				indexFile = _websiteConfig.index;
		if (config && !config->index.empty())
			indexFile = config->index;
		// If there is an index file, try to serve it
		if (!indexFile.empty())
		{
			ret = _readFile(config->index, body);
			if (ret == SUCCESS)
			{
				_startResponse(200, config->index, body);
				return ;
			}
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
}

void	ClientSession::processRequest()
{
	// Resolve location config based on target path
	const LocationConfig* 		config = _request->resolveLocation(_websiteConfig);
	// Resolve real target path based on root directive
	_request->resolveRealTarget(_websiteConfig);
	// Get allowed methods vector from config/server defaults
	std::vector<std::string>	allowedMethods(config ? config->allowedMethods : _serverConfig.defaultMethods);
	std::string					method = _request->getMethod();
	// Check if protocol version is handled by server
	if (find(_serverConfig.serverProtocols.begin(), _serverConfig.serverProtocols.end(), _request->getProtocol()) == _serverConfig.serverProtocols.end())
		_startResponse(505);
	// Check if method is handled by server
	else if (find(_serverConfig.serverMethods.begin(), _serverConfig.serverMethods.end(), method) == _serverConfig.serverMethods.end())
		_startResponse(501);
	// Check if location is a redirect
	else if (config && config->redirectCode)
		_startResponse(config->redirectCode, config->redirect);
	// Check if method is allowed by location
	else if (find(allowedMethods.begin(), allowedMethods.end(), method) == allowedMethods.end())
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