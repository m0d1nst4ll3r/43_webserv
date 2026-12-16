#include "ServerConfig.hpp"
#include "ClientSession.hpp"
#include "HTTPRequest.hpp"
#include "Utils.hpp"
#include <iostream>
#include <sstream>
#include <string>
#include <algorithm>

namespace
{
	bool	hasHeader(const std::vector<std::pair<std::string, std::string> >& headers, const std::string& toFind)
	{
		for (std::vector<std::pair<std::string, std::string> >::const_iterator it = headers.begin(); it != headers.end(); ++it)
		{
			if (it->first == toFind)
				return true;
		}
		return false;
	}

	std::vector<std::pair<std::string, std::string> >::const_iterator getHeader(const std::vector<std::pair<std::string, std::string> >& headers, const std::string& toFind)
	{
		for (std::vector<std::pair<std::string, std::string> >::const_iterator it = headers.begin(); it != headers.end(); ++it)
		{
			if (it->first == toFind)
				return it;
		}
		return headers.end();
	}

	bool	isValidStatus(const std::string& str)
	{
		// Verify printable
		for (size_t i = 0; i < str.size(); ++i)
		{
			unsigned char c = static_cast<unsigned char>(str[i]);
			// Allow htab
			if (!std::isprint(c) && c != 9)
				return false;
		}
		// At least 3 digits
		if (str.size() < 3)
			return false;
		if (!::isdigit(static_cast<unsigned char>(str[0]))
			|| !::isdigit(static_cast<unsigned char>(str[0]))
			|| !::isdigit(static_cast<unsigned char>(str[0])))
			return false;
		// Only 2XX 3XX 4XX 5XX
		if (std::string("2345").find(str[0]) == std::string::npos)
			return false;
		// We consider space optional (this is a choice)
		if (str.size() > 3 && str[3] != ' ')
			return false;
		// Do not check text beyond prior printable check
		return true;
	}

	bool    checkPercent(const std::string& s)
	{
		size_t    pos = 0;

		while ((pos = s.find('%', pos)) != std::string::npos)
		{
			if (!std::isxdigit(static_cast<unsigned char>(s[pos + 1]))
			|| !std::isxdigit(static_cast<unsigned char>(s[pos + 2])))
				return false;
			// Reject 0
			if (s[pos + 1] == '0' && s[pos + 2] == '0')
				return false;
			// Reject '/'
			if (s[pos + 1] == '2' && (s[pos + 2] == 'F' || s[pos + 2] == 'f'))
				return false;
			pos++;
		}
		return true;
	}

	bool	isValidLocalPath(const std::string& str)
	{
		// Always starts with '/'
		if (str[0] != '/')
			return false;
		// Verify all characters
		std::string	allowedTargetChars("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789/?%-_.~:@!$&'()*+,;=");
		if (str.find_first_not_of(allowedTargetChars) != std::string::npos)
			return false;
		// Check percent encoding
		if (!checkPercent(str))
			return false;
		// Do not split or decode yet - this is done later, during internal redirect
		return true;
	}

	bool	isValidLocation(const std::string& str)
	{
		if (str.empty())
			return false;
		// Find ':'
		size_t	colonPos = str.find(':');
		// Local target
		if (colonPos == std::string::npos)
			return isValidLocalPath(str);
		// Split into scheme/rest
		std::string	scheme = str.substr(0, colonPos);
		std::string	rest = str.substr(colonPos + 1);
		// Check not empty
		if (scheme.empty() || rest.empty())
			return false;
		// Check scheme starts with alpha
		if (!::isalpha(scheme[0]))
			return false;
		// Leave it at that by choice, but we could check further if needed
		return true;
	}

	bool	isValidContentType(const std::string& str)
	{
		// Verify printable
		for (size_t i = 0; i < str.size(); ++i)
		{
			unsigned char c = static_cast<unsigned char>(str[i]);
			// Allow htab
			if (!std::isprint(c) && c != 9)
				return false;
		}
		// Needs a '/'
		size_t		slashPos = str.find('/');
		if (slashPos == std::string::npos)
			return false;
		// Split into type/subtype
		std::string	type = str.substr(0, slashPos);
		std::string	subtype = str.substr(slashPos + 1);
		// Check not empty
		if (type.empty() || subtype.empty())
			return false;
		// Leave it at that by choice, but we could check type/subtype further if needed
		return true;
	}

	// Verify header name contains only allowed characters
	bool	isValidHeaderName(const std::string& str)
	{
		if (str.empty())
			return false;
		std::string	allowedTargetChars("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789!#$%&'*+-.^_`|~");
		if (str.find_first_not_of(allowedTargetChars) != std::string::npos)
			return false;
		return true;
	}

	bool	isValidHeaderValue(const std::string& str)
	{
		for (size_t i = 0; i < str.size(); ++i)
		{
			unsigned char c = static_cast<unsigned char>(str[i]);
			// Allow legacy non-ASCII bytes (> 127)
			// Allow htab
			// Reject other non-printables
			if ((c < 32 && c != 9) || c == 127)
				return false;
		}
		return true;
	}

	// Verify and extract pair
	bool	extractKeyValuePair(const std::string& line, std::pair<std::string, std::string>& pair)
	{
		// Get ':' pos
		size_t	colonPos = line.find(':');
		if (colonPos == std::string::npos)
			return false;

		// Split left side
		pair.first = line.substr(0, colonPos);
		// To lowercase (header names are case insensitive)
		std::transform(pair.first.begin(), pair.first.end(), pair.first.begin(), ::tolower);
		// Check syntax
		if (!isValidHeaderName(pair.first))
			return false;

		// Split right side
		std::string	rawValue = line.substr(colonPos + 1);
		pair.second.clear();
		// Trim whitespaces
		size_t	first = rawValue.find_first_not_of(" \t");
		if (first != std::string::npos)
		{
			size_t	last = rawValue.find_last_not_of(" \t");
			pair.second = rawValue.substr(first, last - first + 1);
		}
		// Check allowed characters
		if (!isValidHeaderValue(pair.second))
			return false;

		return true;
	}

	bool	parseHeaderLine(const std::string& line, std::vector<std::pair<std::string, std::string> >& headers)
	{
		std::pair<std::string, std::string>	pair;
		// Get header pair
		if (!extractKeyValuePair(line, pair))
			return false;
		// Check special headers for duplicates/validity
		if ((pair.first == "content-type" && (hasHeader(headers, pair.first) || !isValidContentType(pair.second)))
			|| (pair.first == "status" && (hasHeader(headers, pair.first) || !isValidStatus(pair.second)))
			|| (pair.first == "location" && (hasHeader(headers, pair.first) || !isValidLocation(pair.second))))
			return false;
		// Add header if all is valid
		// Do not add headers we don't want to forward
		if (pair.first != "connection" && pair.first != "keep-alive" && pair.first != "transfer-encoding"
			&& pair.first != "content-length" && pair.first != "upgrade" && pair.first != "te"
			&& pair.first != "trailer")
			headers.push_back(pair);
		return true;
	}

	void	decodePercent(std::string& s)
	{
		std::string		res;
		unsigned char	val;

		for (std::string::iterator it = s.begin(); it != s.end(); ++it)
		{
			if (*it == '%')
			{
				val = toHexDigit(*(it + 1)) * 16 + toHexDigit(*(it + 2));
				res.push_back(val);
				it += 2;
			}
			else
				res.push_back(*it);
		}
		s = res;
	}

	void    normalizePath(std::string& path)
	{
		std::string					result("/");
		std::vector<std::string>	parts;
		size_t						start;
		size_t						end = 0;
		bool						trailingSlash = path[path.size() - 1] == '/';

		// Push & pop
		while ((start = path.find_first_not_of('/', end)) != std::string::npos)
		{
			end = path.find_first_of('/', start);
			std::string    part = path.substr(start, end - start);
			if (part == "." || part == "..")
			{
				if (end == std::string::npos)
					trailingSlash = true; // Preserve trailing slash on e.g "/1/."
				if (part == ".." && !parts.empty())
					parts.pop_back();
			}
			else
				parts.push_back(part);
		}

		// Write results
		for (std::vector<std::string>::iterator it = parts.begin(); it != parts.end();++it)
		{
			if (it != parts.begin())
				result.append("/");
			result.append(*it);
		}

		// Append last '/'
		if (trailingSlash && parts.size() > 0)
			result.push_back('/');

		path = result;
	}

	void	normalizeTargetPath(const std::string& target, std::string& normalizedTarget, std::string& query)
	{
		// Split into target and query
		size_t qmarkPos = target.find('?');
		normalizedTarget = target.substr(0, qmarkPos);
		query.clear();
		if (qmarkPos != std::string::npos)
			query = target.substr(qmarkPos + 1);

		// Decode percent-encoding for target
		decodePercent(normalizedTarget);

		// Normalize target path
		normalizePath(normalizedTarget);
	}
}

bool	ClientSession::_parseCGIResponse(const std::string& cgiResponse, std::vector<std::pair<std::string, std::string> >& headers, std::string& body)
{
	if (cgiResponse.empty())
		return false;

	headers.clear();
	body.clear();

	std::istringstream	stream(cgiResponse);
	std::string			line;
	while (std::getline(stream, line))
	{
		// Handle CRLF (\r\n)
		if (!line.empty() && line[line.size() - 1] == '\r')
			line.erase(line.size() - 1);
		// Empty line means end of headers
		if (line.empty())
			break;
		// Check line size
		if (line.size() > _serverConfig.headerLineMaxLength
			|| !parseHeaderLine(line, headers))
			return false;
	}
	// Put rest into body
	body = std::string(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());


	// Differentiate type of CGI response and enforce some rules:
	// - Document (Content-Type required, Location forbidden)
	if (hasHeader(headers, "content-type") && !hasHeader(headers, "location"))
	{
		// 3XX reserved for redirections
		if (hasHeader(headers, "status") && getHeader(headers, "status")->second[0] == '3')
			return false;
	}
	// - Local/client redirect (Location required, Content-Type and Status forbidden)
	else if (hasHeader(headers, "location") && !hasHeader(headers, "content-type") && !hasHeader(headers, "status"))
	{
		// Cannot have a body
		if (!body.empty())
			return false;
		// Cannot have ANY other headers
		// (client redirect can have CGI extensions, but we do not handle by choice)
		if (headers.size() > 1)
			return false;
	}
	// - Client redirect with document (Location, Content-Type and Status required)
	else if (hasHeader(headers, "location") && hasHeader(headers, "content-type") && hasHeader(headers, "status"))
	{
		// Cannot be a local redirect
		if (getHeader(headers, "location")->second[0] == '/')
			return false;
	}
	// Else, not a valid response
	else
		return false;


	// Enforce following rules regardless of response type:
	// If has body, must have Content-Type
	if (!body.empty() && !hasHeader(headers, "content-type"))
		return false;
	// Responses 204, 304 and 205 disallow body
	if (hasHeader(headers, "status")
		&& (!getHeader(headers, "status")->second.compare(0, 3, "204")
			|| !getHeader(headers, "status")->second.compare(0, 3, "304")
			|| !getHeader(headers, "status")->second.compare(0, 3, "205"))
		&& !body.empty())
		return false;

	return true;
}

// Restart a new request with new location as target
// New request has old protocol, no headers, no body
// Everything else stays the same
void	ClientSession::_internalRedirectCGI(const std::string& target)
{
	// Check recurse depth
	if (static_cast<unsigned long>(++_recurseLevel) > _serverConfig.cgiRecurseLimit)
	{
		_startResponse(500);
		return;
	}
	// Extract target/query and normalize target
	std::string	normalizedTarget;
	std::string	query;
	normalizeTargetPath(target, normalizedTarget, query);
	// Figure out connection
	std::string connection = "close";
	if (_keepAlive)
		connection = "keep-alive";
	// Replace request
	HTTPRequest* newRequest = new HTTPRequest(_request->getProtocol(), normalizedTarget, query, connection);
	delete _request;
	_request = newRequest;
	// Go another round
	_processRequest();
}

void	ClientSession::_startResponseCGI(const std::vector<std::pair<std::string, std::string> >& headers, const std::string& body)
{
	// ============== First line ==============
	// Protocol
	_sendBuffer.append(_request->getProtocol());
	// Status code
	if (hasHeader(headers, "status"))
		_sendBuffer.append(' ' + getHeader(headers, "status")->second);
	else if (hasHeader(headers, "location"))
		_sendBuffer.append(" 302 Found");
	else
		_sendBuffer.append(" 200 OK");
	// Newline
	_sendBuffer.append("\r\n");

	// ================ Headers ===============
	// Content-Length
	_sendBuffer.append("Content-Length: " + toString(body.size()) + "\r\n");
	// Connection
	if (!_keepAlive)
		_sendBuffer.append("Connection: close\r\n");
	// Other
	for (std::vector<std::pair<std::string, std::string> >::const_iterator it = headers.begin(); it != headers.end(); ++it)
		_sendBuffer.append(toTitleCase(it->first) + ": " + it->second + "\r\n");
	// Newline
	_sendBuffer.append("\r\n");

	// ================= Body =================
	if (_originMethod != "HEAD")
		_sendBuffer.append(body);

	_socket.setSend();
	_state = SENDING_RESPONSE;
	_lastActivity = std::time(0);
}

void	ClientSession::notifyCGISuccess(std::string cgiResponse)
{
	// Clear CGICall object - server loop will handle its waitpid reaping
	_cgiCall = 0;

	// Parse the response, get the headers and body
	std::vector<std::pair<std::string, std::string> > headers;
	std::string body;
	if (!_parseCGIResponse(cgiResponse, headers, body))
		_startResponse(502);

	// Internal redirect
	else if (hasHeader(headers, "location") && getHeader(headers, "location")->second[0] == '/')
		_internalRedirectCGI(getHeader(headers, "location")->second);

	// Normal response
	else
		_startResponseCGI(headers, body);
}

void	ClientSession::notifyCGIFailure(int code)
{
	_cgiCall = 0;
	_startResponse(code);
}
