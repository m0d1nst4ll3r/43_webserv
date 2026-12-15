#include "ClientSession.hpp"
#include "ServerConfig.hpp"
#include "Config.hpp"
#include "LocationConfig.hpp"
#include "HTTPRequest.hpp"
#include "Utils.hpp"
#include <string>
#include <map>
#include <vector>
#include <iostream>

std::string	ClientSession::_getContentType(const std::string& file)
{
	std::string	fileExt;
	size_t		dotPos = file.find_last_of('.');
	if (dotPos != std::string::npos)
		fileExt = file.substr(dotPos + 1);
	std::map<std::string, std::string>::const_iterator it = _serverConfig.contentTypes.find(fileExt);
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
	std::map<int, std::string>::const_iterator isit = _serverConfig.codeStrings.find(code);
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
	if (!_keepAlive)
		response.append("Connection: close\r\n");
	// Other
	for (std::map<std::string, std::string>::const_iterator ssit = headers.begin(); ssit != headers.end(); ++ssit)
		response.append(toTitleCase(ssit->first) + ": " + ssit->second + "\r\n");
	// Newline
	response.append("\r\n");

	// ================= Body =================
	response.append(body);

	return response;
}

std::string	ClientSession::_getErrorFile(int code)
{
	std::map<int, std::string>::const_iterator	it = _websiteConfig.errorPages.find(code);
	if (it != _websiteConfig.errorPages.end())
		return it->second;
	return "";
}

std::string	ClientSession::_getAllowedMethodsStr(const LocationConfig* config)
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

// Minimal message to save on bytes
std::string		ClientSession::_produceDefaultErrorPage(int code)
{
	// Produce error string e.g "404 Not Found"
	std::string	errorStr = toString(code);
	std::map<int, std::string>::const_iterator it = _serverConfig.codeStrings.find(code);
	if (it != _serverConfig.codeStrings.end())
		errorStr.append(' ' + it->second);

	// Produce page
	std::string	errorPage = "<html>\n<head><title>" + errorStr + "</title></head>\n";
	errorPage.append("<body>\n<center><h1>" + errorStr + "</h1></center>\n");
	errorPage.append("<hr><center>" + _serverConfig.serverSoftware + "</center>\n</body>\n</html>");

	return errorPage;
}

#include "Color.hpp"

// Swaps state, registers EPOLLOUT, adds headers
// A target value can be provided (for POST, redirect response)
// Body can be provided (for GET response)
void	ClientSession::_startResponse(int code, const std::string& target, std::string body)
{
	std::map<std::string, std::string>	headers;
	std::string							file;
	std::string							protocol = _request ? _request->getProtocol() : "HTTP/1.1";

	if (_request)
		std::cout << "Sending response   " << Color::CYAN <<  _request->getTarget() << Color::RESET << "\n";
	else
		std::cout << "Sending response   " << Color::RED << code << Color::RESET << "\n";

	// Error specific operations 4XX 5XX
	if (code / 100 == 4 || code / 100 == 5)
	{
		// Find error file in config, if any, and read it, if possible
		file = _getErrorFile(code);
		FileStatus	ret = UNKNOWNERR;
		if (!file.empty())
			ret = _readFile(file, body);
		// Generate default error page
		if (ret != SUCCESS)
		{
			file = ".html";
			body = _produceDefaultErrorPage(code);
		}

		// Add error-specific headers
		if (code == 405) // Forbidden method, Allow header
			headers["Allow"] = _getAllowedMethodsStr(_request->getConfig());
		if (code == 429) // Rate limiting, Retry-After header
			headers["Retry-After"] = "60"; // TODO (no token bucket logic for now)
	}

	// Add redirect header for 3XX and 201
	if (code / 100 == 3 || code == 201)
	headers["Location"] = target;

	// Communicate source file name for GET 200 response Content-Type
	if (code == 200 && body.size())
		file = target;

	_sendBuffer = _produceResponse(protocol, code, file, headers, body);
	_socket.setSend();
	_state = SENDING_RESPONSE;
	_lastActivity = std::time(0);
}
