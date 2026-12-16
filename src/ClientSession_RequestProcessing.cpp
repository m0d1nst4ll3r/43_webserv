#include "WebServer.hpp"
#include "ClientSession.hpp"
#include "HTTPRequest.hpp"
#include "Config.hpp"
#include "LocationConfig.hpp"
#include "ServerConfig.hpp"
#include "ListenSocket.hpp"
#include "CGICall.hpp"
#include "Utils.hpp"
#include <string>
#include <cstdio>
#include <sys/stat.h>
#include <sstream>
#include <fcntl.h>
#include <unistd.h>
#include <algorithm>
#include <cerrno>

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
		try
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
		catch (const std::exception& e)
		{
			if (_cgiCall)
			{
				_cgiCall->emergencyStop();
				_cgiCall = 0;
			}
			_startResponse(500);
		}
	}
}

void	ClientSession::_internalRedirect(const std::string& path)
{
	// Check recurse depth
	if (static_cast<unsigned long>(++_recurseLevel) > _serverConfig.cgiRecurseLimit)
	{
		_startResponse(500);
		return;
	}
	// Change request target
	std::string oldPath(_request->getTarget());
	std::string	newPath(oldPath);
	if (oldPath[oldPath.size() - 1] != '/')
		newPath.push_back('/');
	newPath.append(path);
	_request->redirect(newPath);
	// Go another round
	_processRequest();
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
		// Check autoindex directive: if it is on, generate autoindex page
		if (config && config->autoindex)
			_processGETAutoIndex();
		// Else, local redirect with index file
		else
		{
			// Internal redirect with index file
			// Seek index in:
			// 1. Location config
			// 2. Global config
			// 3. Server default config
			if (config && !config->index.empty())
				_internalRedirect(config->index);
			else if (!_websiteConfig.index.empty())
				_internalRedirect(_websiteConfig.index);
			else
				_internalRedirect(_serverConfig.defaultIndex);
		}
	}
}

void	ClientSession::_postFileAlreadyExist(const std::string& filePath, const std::string& body)
{
	std::string tmp;
	int	counter = 0;
	int fd;

	while (true)
	{
		std::ostringstream oss;
		oss << filePath << "." << counter << ".tmp";
		tmp = oss.str();

		fd = open(tmp.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0644);

		if (fd != -1)
			break;
		if (errno != EEXIST)
		{
			_startResponse(500);
			return ;
		}
		counter++;
	}

	if (writeFile(fd, body))
	{
		unlink(tmp.c_str());
		_startResponse(500);
		return ;
	}

	//Replacing the old file by the new one.
	int	ret = rename(tmp.c_str(), filePath.c_str());
	if (ret == -1)
	{
		unlink(tmp.c_str());
		_startResponse(500);
		return ;
	}
	_startResponse(204);
}

// Attempt to open and write static file
// Upon success or failure, starts a response
void	ClientSession::_processPOST()
{
	const LocationConfig*	config = _request->getConfig();

	// Check if upload is enabled for this location
	if (!config || !config->uploadEnabled)
	{
		_startResponse(403);
		return ;
	}
	
	FileStatus	ret = _testFilePost(_request->getRealTarget());

	// 500 Internal Server Error
	if (ret == UNKNOWNERR)
		_startResponse(500);
	// 403 Forbidden
	else if (ret == NOREG || ret == NOPERMS)
		_startResponse(403);
	// 404 Not Found
	else if (ret == NOEXIST)
		_startResponse(404);
	else
	{
		std::string				filePath = _request->getRealTarget();
		std::string				body = _request->getBody();
		std::string				target = _request->getTarget();

		int	fd;
		
		fd = open(filePath.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0644);
		// File doesn't exist so we can create it and write into it
		if (fd != -1)
		{
			if (writeFile(fd, body))
			{
				unlink(filePath.c_str());
				_startResponse(500);
				return ;
			}
			_startResponse(201, target);
			return;
		}
		// File already exist so we create a temporay one.
		// If everything OK, we remplace the already existing file content by the temporary one.
		else if (errno == EEXIST)
		{
			_postFileAlreadyExist(filePath, body);
			return ;
		}
		else if (errno == EACCES)
		{
			_startResponse(403);
			return;
		}
		else
		{
			_startResponse(500);
			return ;
		}
	}
}

FileStatus	ClientSession::_fileDelete()
{
	struct stat	info;
	std::string	realTarget = _request->getRealTarget();
	
	if (stat(realTarget.c_str(), &info) == -1)
	{
		if (errno == ENOENT)
			return NOEXIST;
		if (errno == EACCES)
			return NOPERMS;
		return UNKNOWNERR;
	}
	// Check if it's a directory, prevent from deleting root too
	if (!S_ISREG(info.st_mode))
		return NOREG;

	int ret = unlink(realTarget.c_str());

	// Delete correctly done
	if (ret == 0)
		return SUCCESS;
	// Access refused || Non autorized operation
	if (errno == EACCES || errno == EPERM)
		return NOPERMS;
	// Other error
	return UNKNOWNERR;
	
}

// Attempt to unlink static file
// Upon success or failure, starts a response
void	ClientSession::_processDELETE()
{
	const LocationConfig*	config = _request->getConfig();

	// Check if delete is enabled for this location
	if (!config || !config->deleteEnabled)
	{
		_startResponse(403);
		return ;
	}

	// Attempt to delete file
	FileStatus ret = _fileDelete();
	// 204 No Content (success)
	if (ret == SUCCESS)
		_startResponse(204);
	// 404 Not Found
	else if (ret == NOEXIST)
		_startResponse(404);
	// 403 Forbidden
	else if (ret == NOPERMS || ret == ISFOLDER || ret == NOREG)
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
	// Write origin method if not recursed yet
	if (!_recurseLevel)
		_originMethod = _request->getMethod();

	// Check if protocol version is handled by server
	if (std::find(_serverConfig.serverProtocols.begin(), _serverConfig.serverProtocols.end(), _request->getProtocol()) == _serverConfig.serverProtocols.end())
	{
		_startResponse(505);
		return;
	}

	// Handle Connection and _keepAlive flag
	if ((_request->getProtocol() == "HTTP/1.1" && _request->hasConnectionToken("close"))
		|| (_request->getProtocol() == "HTTP/1.0" && !_request->hasConnectionToken("keep-alive")))
		_keepAlive = false;

	// Check if method is handled by server
	if (std::find(_serverConfig.serverMethods.begin(), _serverConfig.serverMethods.end(), method) == _serverConfig.serverMethods.end())
		_startResponse(501);
	// Check if expect header is present (do not handle for now)
	else if (_request->hasHeader("expect"))
		_startResponse(417);
	// Check if location is a redirect
	else if (config && config->redirectCode)
		_startResponse(config->redirectCode, config->redirect);
	// Check if method is allowed by location
	else if (std::find(allowedMethods.begin(), allowedMethods.end(), method) == allowedMethods.end())
		_startResponse(405);
	else
	{
		// Differentiate between static and dynamic resource
		if (config && std::find(config->cgiMethods.begin(), config->cgiMethods.end(), method) != config->cgiMethods.end() && _request->isCGI())
			_processCGI(); // Call CGI handler function
		else if (method == "GET" || method == "HEAD")
			_processGET(); // Call static GET function
		else if (method == "POST")
			_processPOST(); // Call static POST function
		else if (method == "DELETE")
			_processDELETE(); // Call static DELETE function
	}
}
