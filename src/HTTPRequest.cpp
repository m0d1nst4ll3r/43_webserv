#include "HTTPRequest.hpp"
#include "Config.hpp"
#include "LocationConfig.hpp"
#include "Utils.hpp"
#include <string>
#include <map>
#include <algorithm>

HTTPRequest::HTTPRequest()
: _method(),
	_target(),
	_realTarget(),
	_query(),
	_protocol(),
	_headers(),
	_connectionTokens(),
	_body(),
	_config()
{
}

HTTPRequest::HTTPRequest(const std::string& protocol, const std::string& target, const std::string& query, const std::string& connection)
: _method("GET"),
	_target(target),
	_realTarget(),
	_query(query),
	_protocol(protocol),
	_headers(),
	_connectionTokens(1, connection),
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
	_connectionTokens(toCopy._connectionTokens),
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
		_connectionTokens = op._connectionTokens;
		_body = op._body;
		_config = op._config;
	}
	return *this;
}

const std::string&	HTTPRequest::getMethod() const
{
	return _method;
}

const std::string&	HTTPRequest::getTarget() const
{
	return _target;
}

const std::string&	HTTPRequest::getRealTarget() const
{
	return _realTarget;
}

const std::string&	HTTPRequest::getQuery() const
{
	return _query;
}

const std::string&	HTTPRequest::getProtocol() const
{
	return _protocol;
}

const std::string&	HTTPRequest::getBody() const
{
	return _body;
}

const LocationConfig*	HTTPRequest::getConfig() const
{
	return _config;
}

const std::map<std::string, std::string>&	HTTPRequest::getHeaders() const
{
	return _headers;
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

bool	HTTPRequest::hasConnectionToken(const std::string& name) const
{
	return std::find(_connectionTokens.begin(), _connectionTokens.end(), name) != _connectionTokens.end();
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
	size_t	dotPos = _realTarget.find_last_of('.');
	return dotPos != std::string::npos && _config && _config->cgiExtension == _realTarget.substr(dotPos);
}

bool	HTTPRequest::isAutoIndex() const
{
	return _config && _config->autoindex;
}

void	HTTPRequest::redirect(const std::string& newTarget)
{
	// Change target
	_target = newTarget;
	// Clear some attributes
	_config = 0;
	_query.clear();
	_realTarget.clear();
	// Everything else stays the same
}
