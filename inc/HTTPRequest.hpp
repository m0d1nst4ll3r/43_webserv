#ifndef HTTPREQUEST_HPP
#define HTTPREQUEST_HPP

#include <string>
#include <map>

class Config;
class LocationConfig;

class HTTPRequest
{
	public:

	HTTPRequest();
	HTTPRequest(const std::string& protocol, const std::string& target, const std::string& query);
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
	std::vector<std::string>			_connectionTokens;
	std::string							_body;
	const LocationConfig*				_config;
};

#endif /* HTTPREQUEST_HPP */