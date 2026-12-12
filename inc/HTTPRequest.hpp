#ifndef HTTPREQUEST_HPP
#define HTTPREQUEST_HPP

#include <vector>
#include <string>
#include <map>

class Config;
class LocationConfig;

class HTTPRequest
{
	public:

	HTTPRequest();
	HTTPRequest(const std::string& protocol, const std::string& target, const std::string& query, const std::string& connection);
	~HTTPRequest();
	HTTPRequest(const HTTPRequest& toCopy);
	HTTPRequest& operator=(const HTTPRequest& op);

	// Getters
	const std::string&		getMethod() const;
	const std::string&		getTarget() const;
	const std::string&		getRealTarget() const;
	const std::string&		getQuery() const;
	const std::string&		getProtocol() const;
	const std::string&		getBody() const;
	const LocationConfig*	getConfig() const;
	const std::map<std::string, std::string>&	getHeaders() const;

	// Container manip
	bool		hasHeader(const std::string& name) const;
	std::string	getHeader(const std::string& name) const;
	bool		hasConnectionToken(const std::string& name) const;

	// Fill body while parsing
	void		appendBody(const std::string& data);

	// Self utility request processing
	const LocationConfig*	resolveLocation(const Config& config);
	std::string				resolveRealTarget(const Config& config);
	bool					isCGI() const;
	bool					isAutoIndex() const;

	// Internal redirect
	void	redirect(const std::string& newTarget);

	private:

	// Request parser has access to private attributes
	friend class HTTPRequestParser;

	std::string							_method;
	std::string							_target;
	std::string							_realTarget;
	std::string							_query;
	std::string							_protocol;
	std::map<std::string, std::string>	_headers;
	std::vector<std::string>			_connectionTokens;
	std::string							_body;
	const LocationConfig*				_config;
};

#endif /* HTTPREQUEST_HPP */
