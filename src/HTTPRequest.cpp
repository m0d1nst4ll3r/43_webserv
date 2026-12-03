#include "HTTPRequest.hpp"

HTTPRequest::HTTPRequest()
: _method(), _path(), _query(), _protocol(), _body(), _headers()
{}

HTTPRequest::~HTTPRequest() {}


const std::string& HTTPRequest::getMethod() const
{
	return _method;
}

const std::string& HTTPRequest::getPath() const
{
	return _path;
}

const std::string& HTTPRequest::getQuery() const
{
	return _query;
}

const std::string& HTTPRequest::getProtocol() const
{
	return _protocol;
}

const std::string& HTTPRequest::getBody() const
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

const std::string& HTTPRequest::getHeader(const std::string& name) const
{
	static const std::string empty;

	std::map<std::string, std::string>::const_iterator it =
		_headers.find(name);

	if (it == _headers.end())
		return empty;

	return it->second;
}