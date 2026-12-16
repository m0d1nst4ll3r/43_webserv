#ifndef SERVERCONFIG_HPP
#define SERVERCONFIG_HPP

#include <string>
#include <vector>
#include <map>

struct ServerConfig
{
	unsigned long	msServerLoopTimeout;	// Time in ms after which server loop will iterate even without events
	// All subsequent time values are in seconds
	unsigned long	keepAliveTime;			// How long to keep inactive client session alive
	unsigned long	requestHeaderTime;		// How long to keep reading request headers
	unsigned long	requestBodyTime;		// How long to keep reading request body
	unsigned long	responseTime;			// How long to keep sending a response
	unsigned long	cgiExecutionTime;		// How long to wait for a CGI task to complete
	unsigned long	cgiKillTime;			// How long to wait before escalating SIGTERM to SIGKILL for CGI
	unsigned long	cgiKillWaitTime;		// How long to wait after SIGKILL before giving up
	unsigned long	cgiRecurseLimit;		// How many CGI scripts can chain before 500 response
	unsigned long	maxConnections;			// How many concurrent connections max
	unsigned long	maxConnectionsPerIP;	// -
	unsigned long	maxListens;				// How many websites max
	unsigned long	requestLineMaxLength;	// Max length for request line (first line)
	unsigned long	headerLineMaxLength;	// Max length for a single header line
	unsigned long	requestHeaderMaxLength;	// Max length for request headers section
	unsigned long	requestBodyDfltLength;	// Default request body length
	unsigned long	requestBodyMaxLength;	// Max length for request body
	unsigned long	cgiResponseMaxLength;	// Max length for CGI response
	unsigned long	fileMaxLength;			// Max static file size with GET/error page
	std::vector<std::string>			defaultMethods;	// In the absence of any location
	std::vector<std::string>			serverProtocols;// What protocols the server accepts
	std::vector<std::string>			serverMethods;	// What methods the server accepts
	std::vector<std::string>			cgiBaseEnv;		// What to put in cgi base environment
	std::map<int, std::string>			codeStrings;	// 200 -> "OK", etc...
	std::map<std::string, std::string>	contentTypes;	// "txt" -> "text/plain", etc...
	std::string							defaultType;	// For non-recognized extensions
	std::string							defaultIndex;	// Default index page if directive absent
	std::string							serverSoftware;	// This server app name

	ServerConfig()
	:	msServerLoopTimeout(100),
		keepAliveTime(10),
		requestHeaderTime(10),
		requestBodyTime(10),
		responseTime(10),
		cgiExecutionTime(5),
		cgiKillTime(1),
		cgiKillWaitTime(1),
		cgiRecurseLimit(10),
		maxConnections(256),
		maxConnectionsPerIP(20),
		maxListens(32),
		requestLineMaxLength(8000),
		headerLineMaxLength(8000),
		requestHeaderMaxLength(32000),
		requestBodyDfltLength(10000000),
		requestBodyMaxLength(50000000),
		cgiResponseMaxLength(64000000),
		fileMaxLength(500000000),
		defaultType("application/octet-stream"),
		defaultIndex("index.html"),
		serverSoftware("webserv/1.0")
	{
		serverProtocols.push_back("HTTP/1.1");
		serverProtocols.push_back("HTTP/1.0");
		serverMethods.push_back("GET");
		serverMethods.push_back("HEAD");
		serverMethods.push_back("POST");
		serverMethods.push_back("DELETE");
		defaultMethods.push_back("GET");
		codeStrings[100] = "Continue";
		codeStrings[101] = "Switching Protocols";
		codeStrings[103] = "Early Hints";
		codeStrings[200] = "OK";
		codeStrings[201] = "Created";
		codeStrings[202] = "Accepted";
		codeStrings[203] = "Non-Authoritative Information";
		codeStrings[204] = "No Content";
		codeStrings[205] = "Reset Content";
		codeStrings[206] = "Partial Content";
		codeStrings[207] = "Multi-Status";
		codeStrings[208] = "Already Reported";
		codeStrings[226] = "IM Used";
		codeStrings[300] = "Multiple Choices";
		codeStrings[301] = "Moved Permanently";
		codeStrings[302] = "Found";
		codeStrings[303] = "See Other";
		codeStrings[304] = "Not Modified";
		codeStrings[307] = "Temporary Redirect";
		codeStrings[308] = "Permanent Redirect";
		codeStrings[400] = "Bad Request";
		codeStrings[401] = "Unauthorized";
		codeStrings[402] = "Payment Required";
		codeStrings[403] = "Forbidden";
		codeStrings[404] = "Not Found";
		codeStrings[405] = "Method Not Allowed";
		codeStrings[406] = "Not Acceptable";
		codeStrings[407] = "Proxy Authentication Required";
		codeStrings[408] = "Request Timeout";
		codeStrings[409] = "Conflict";
		codeStrings[410] = "Gone";
		codeStrings[411] = "Length Required";
		codeStrings[412] = "Precondition Failed";
		codeStrings[413] = "Content Too Large";
		codeStrings[414] = "URI Too Long";
		codeStrings[415] = "Unsupported Media Type";
		codeStrings[416] = "Range Not Satisfiable";
		codeStrings[417] = "Expectation Failed";
		codeStrings[418] = "I'm a teapot";
		codeStrings[421] = "Misdirected Request";
		codeStrings[422] = "Unprocessable Content";
		codeStrings[423] = "Locked";
		codeStrings[424] = "Failed Dependency";
		codeStrings[425] = "Too Early";
		codeStrings[426] = "Upgrade Required";
		codeStrings[428] = "Precondition Required";
		codeStrings[429] = "Too Many Requests";
		codeStrings[431] = "Request Header Fields Too Large";
		codeStrings[451] = "Unavailable For Legal Reasons";
		codeStrings[500] = "Internal Server Error";
		codeStrings[501] = "Not Implemented";
		codeStrings[502] = "Bad Gateway";
		codeStrings[503] = "Service Unavailable";
		codeStrings[504] = "Gateway Timeout";
		codeStrings[505] = "HTTP Version Not Supported";
		codeStrings[506] = "Variant Also Negotiates";
		codeStrings[507] = "Insufficient Storage";
		codeStrings[508] = "Loop Detected";
		codeStrings[510] = "Not Extended";
		codeStrings[511] = "Network Authentication Required";
		contentTypes["html"] = "text/html";
		contentTypes["htm"] = "text/html";
		contentTypes["css"] = "text/css";
		contentTypes["js"] = "text/javascript";
		contentTypes["txt"] = "text/plain";
		contentTypes["json"] = "application/json";
		contentTypes["png"] = "image/png";
		contentTypes["jpg"] = "image/jpeg";
		contentTypes["jpeg"] = "image/jpeg";
		contentTypes["gif"] = "image/gif";
		contentTypes["pdf"] = "application/pdf";
		contentTypes["ico"] = "image/vnd.microsoft.icon";
		contentTypes["woff2"] = "font/woff2";
		cgiBaseEnv.push_back("PATH=/usr/local/bin:/usr/bin:/bin");
		cgiBaseEnv.push_back("LANG=C.UTF-8");
	}
};

#endif /* SERVERCONFIG_HPP */
