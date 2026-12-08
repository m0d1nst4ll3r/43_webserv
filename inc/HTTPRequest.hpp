#ifndef HTTPREQUEST_HPP
#define HTTPREQUEST_HPP

#include <string>
#include <map>

class Config;
class LocationConfig;

// Incomplete class - WIP
//
// This class represents an HTTP Request
// It holds all relevant info about the request
// It holds its method, path, protocol, and all header fields
// It is constructed from an input string - construction will parse the string and throw on error
// Errors detected at construction only include parsing errors (e.g a malformed line)
// (e.g a request that starts with "GET / HTTP/1.1 extragarbage")
// These errors will cause a 400 response
// Other types of errors can be checked with methods
//
// Errors will cause a throw for a custom exception
// This custom exception will include extra data, like the error code, and any relevant info
// (to be decided later)
class HTTPRequest
{
	public:

	// Construct from input - will throw for any bad input (custom exception)
	HTTPRequest();
	~HTTPRequest();
	HTTPRequest(const HTTPRequest& toCopy);
	HTTPRequest& operator=(const HTTPRequest& op);

	const std::string&	getMethod() const;
	const std::string&	getTarget() const;
	const std::string&	getRealTarget() const;
	const std::string&	getQuery() const;
	const std::string&	getProtocol() const;
	const std::string&	getBody() const;
	const std::map<std::string, std::string>&	getHeaders() const;
	void		appendBody(const std::string& data);
	bool		hasHeader(const std::string& name) const;
	std::string	getHeader(const std::string& name) const;

	const LocationConfig*	getConfig() const;

	const LocationConfig*	resolveLocation(const Config& config);
	std::string				resolveRealTarget(const Config& config);
	bool					isCGI() const;
	bool					isAutoIndex() const;

	private:

	friend class HTTPRequestParser;

	bool	_checkPercent(const std::string& s);
	bool	_decodePercent(std::string& s);
	void	_normalizePath(std::string& path);
	bool	_decodeTargetPath(const std::string& path, std::string& target, std::string& query);

	std::string							_method;
	std::string							_target;
	std::string							_realTarget;
	std::string							_query;
	std::string							_protocol;
	std::map<std::string, std::string>	_headers;
	std::string							_body;
	const LocationConfig*				_config;
};

#endif /* HTTPREQUEST_HPP */