#include "HTTPRequest.hpp"
#include "Config.hpp"
#include "LocationConfig.hpp"
#include "Utils.hpp"
#include <string>
#include <map>
#include <cctype>

HTTPRequest::HTTPRequest()
: _method(),
	_target(),
	_realTarget(),
	_query(),
	_protocol(),
	_headers(),
	_body(),
	_config()
{
}

HTTPRequest::~HTTPRequest()
{
}

HTTPRequest::HTTPRequest(const HTTPRequest& toCopy)
: _method(toCopy._method),
	_target(toCopy._target),
	_realTarget(toCopy._realTarget),
	_query(toCopy._query),
	_protocol(toCopy._protocol),
	_headers(toCopy._headers),
	_body(toCopy._body),
	_config(toCopy._config)
{
}

HTTPRequest& HTTPRequest::operator=(const HTTPRequest& op)
{
	if (this != &op)
	{
		_method = op._method;
		_target = op._target;
		_realTarget = op._realTarget;
		_query = op._query;
		_protocol = op._protocol;
		_headers = op._headers;
		_body = op._body;
		_config = op._config;
	}
	return *this;
}

std::string	HTTPRequest::getMethod() const
{
	return _method;
}

std::string	HTTPRequest::getTarget() const
{
	return _target;
}

std::string	HTTPRequest::getRealTarget() const
{
	return _realTarget;
}

std::string	HTTPRequest::getQuery() const
{
	return _query;
}

std::string	HTTPRequest::getProtocol() const
{
	return _protocol;
}

std::string	HTTPRequest::getBody() const
{
	return _body;
}

void HTTPRequest::appendBody(const std::string& data)
{
	_body.append(data);
}

bool	HTTPRequest::hasHeader(const std::string& name) const
{
	return _headers.find(name) != _headers.end();
}

std::string	HTTPRequest::getHeader(const std::string& name) const
{
	static const std::string empty;

	std::map<std::string, std::string>::const_iterator it =
		_headers.find(name);

	if (it == _headers.end())
		return empty;

	return it->second;
}

const LocationConfig*	HTTPRequest::getConfig() const
{
	return _config;
}

bool	HTTPRequest::_checkPercent(const std::string& s)
{
	size_t	pos = 0;

	while ((pos = s.find_first_of('%', pos)) != std::string::npos)
	{
		if (!std::isxdigit(static_cast<unsigned char>(s[pos + 1]))
		|| !std::isxdigit(static_cast<unsigned char>(s[pos + 2])))
			return false;
		pos++;
	}
	return true;
}

bool	HTTPRequest::_decodePercent(std::string& s)
{
	std::string		res;
	unsigned char	val;

	for (std::string::iterator it = s.begin(); it != s.end(); ++it)
	{
		if (*it == '%')
		{
			val = htod(*(it + 1)) * 16 + htod(*(it + 2));
			if (!val || val == '/')
				return false;
			res.push_back(val);
			it += 2;
		}
		else
			res.push_back(*it);
	}
	s = res;
	return true;
}

void	HTTPRequest::_normalizePath(std::string& path)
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
		std::string	part = path.substr(start, end - start);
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

// Splits a path which starts with '/' with only one '?' into target and query
// Checks percent-encoding validity for target and query
// Decodes percent-encoding for target (rejects '/' and '\0')
// Normalizes path for target (removes "." "..")
// Writes results in target and query parameters
// Returns true if no errors were found
bool	HTTPRequest::_decodeTargetPath(const std::string& path, std::string& target, std::string& query)
{
	// Check that every '%' is followed by two hexadecimal digits
	if (!_checkPercent(path))
		return false;

	// Split into target and query
	size_t qmarkPos = path.find_first_of('?');
	target = path.substr(0, qmarkPos);
	if (qmarkPos != std::string::npos)
		query = path.substr(qmarkPos + 1);
	else
		query = std::string();

	// Decode percent-encoding for target, reject '/' and '\0'
	if (!_decodePercent(target))
		return false;

	// Normalize target path
	_normalizePath(target);

	return true;
}

// Finds the most precise location possible for _target
// If exact location does not exist, looks up parent locations
// Writes result location in _config, if any is found
// Note that `GET /img HTTP/1.1` does NOT match to `location /img/`
const LocationConfig*	HTTPRequest::resolveLocation(const Config& config)
{
	size_t	highest = 0;

	_config = 0;
	for (std::vector<LocationConfig>::const_iterator it = config.locations.begin(); it != config.locations.end(); ++it)
	{
		size_t	locSize = it->path.size();
		size_t	trgSize = _target.size();
		// Check if location fits inside path and matches beginning of path
		// Location cannot end mid-segment (path /img.old does not match loc /img)
		if (locSize <= trgSize && !_target.compare(0, locSize, it->path)
		&& (it->path[locSize - 1] == '/' || trgSize == locSize || _target[locSize] == '/'))
		{
			if (highest < locSize)
			{
				highest = locSize;
				_config = &*it;
			}
		}
	}
	return _config;
}
// POST /img/small/logo.png

// server { root ./www; }
// location / { ... }
// location /img/ { root ./www/; }
// location /img/small { (pas root) }

// target = /img/small/logo.png
// real   = ./www/img/small/logo.png

// location /contact			-> NO
// location /					-> YES
// location /im					-> NO
// location /img				-> YES
// location /img/				-> YES
// location /img/small			-> YES
// location /img/small/			-> YES
// location /img/small/logo		-> NO
// location /img/small/logo.png -> YES
// location /img/small/logo.png/-> NO

// GET /img/

// location /img				-> YES



std::string	HTTPRequest::resolveRealTarget(const Config& config)
{
	// If location config has root, replace part of URL
	if (_config && !_config->root.empty())
	{
		_realTarget = _target;
		_realTarget.replace(0, _config->path.size(), _config->root);
	}
	// If using global root, only prepend root to URL
	else
		_realTarget = config.root + _target;
	return _realTarget;
}

// Identify if the request targets a CGI resource
bool	HTTPRequest::isCGI() const
{
	size_t	dotPos = _target.find_last_of('.');
	return dotPos != std::string::npos && _config && _config->cgiExtension == _target.substr(dotPos);
}

bool	HTTPRequest::isAutoIndex() const
{
	return _config && _config->autoindex;
}