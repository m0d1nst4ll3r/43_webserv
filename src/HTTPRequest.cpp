#include "HTTPRequest.hpp"
#include <string>
#include <map>

// WIP
HTTPRequest::HTTPRequest(const std::string& input)
: _method(),
	_target(),
	_protocol(),
	_headers(),
	_body()
{
	(void)input;
	// Parsing code to fill method (GET), path (/), protocol (HTTP/1.1) and headers
	// Input has to be exactly:
	// "METHOD PATH PROTOCOL"		Only one space allowed (2 total)
	// "KEY1: VALUE1"				Multiple spaces/tabs allowed (before or after VALUE) -> should trim spaces/tabs around VALUE
	// ...							No spaces in KEY
	// "KEYn: VALUEn"				Any character is possible inside VALUE
	// ""							(empty line)
	// Any exception to these rules should throw an..... exception
}

HTTPRequest::~HTTPRequest()
{
}

HTTPRequest::HTTPRequest(const HTTPRequest& toCopy)
: _method(toCopy._method),
	_target(toCopy._target),
	_protocol(toCopy._protocol),
	_headers(toCopy._headers),
	_body(toCopy._body)
{
}

HTTPRequest& HTTPRequest::operator=(const HTTPRequest& op)
{
	if (this != &op)
	{
		_method = op._method;
		_target = op._target;
		_protocol = op._protocol;
		_headers = op._headers;
		_body = op._body;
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

std::string	HTTPRequest::getProtocol() const
{
	return _protocol;
}

std::string	HTTPRequest::getBody() const
{
	return _body;
}

std::string	HTTPRequest::operator[](const std::string& key) const
{
	std::map<std::string, std::string>::const_iterator it = _headers.find(key);
	if (it != _headers.end())
		return it->second;
	return "";
}