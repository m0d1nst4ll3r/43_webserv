#ifndef HTTPREQUEST_HPP
#define HTTPREQUEST_HPP

#include <map>
#include <string>

class HTTPRequestParser;

class HTTPRequest
{
	public:

	HTTPRequest();
	~HTTPRequest();

	const std::string& getMethod() const;
	const std::string& getPath() const;
	const std::string& getQuery() const;
	const std::string& getProtocol() const;
	const std::string& getBody() const;
	void appendBody(const std::string& data);
	bool hasHeader(const std::string& name) const;
	const std::string& getHeader(const std::string& name) const;

	private:

	friend class HTTPRequestParser;

	std::string							_method;
	std::string							_path;
	std::string							_query;
	std::string							_protocol;
	std::string							_body;
	std::map<std::string, std::string>	_headers;
};

#endif /* HTTPREQUEST_HPP */