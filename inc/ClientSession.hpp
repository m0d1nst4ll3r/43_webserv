#ifndef CLIENTSESSION_HPP
#define CLIENTSESSION_HPP

#include "ServerConfig.hpp"
#include "Config.hpp"
#include "EpollInstance.hpp"
#include "WebServer.hpp"
#include "ListenSocket.hpp"
#include "IOChannel.hpp"
#include "ClientSocket.hpp"
#include "CGICall.hpp"
#include "HTTPRequest.hpp"
#include "FileDescriptor.hpp"
#include <ctime>
#include <stdint.h>
#include <map>

class ClientSocket;

enum ClientSessionState
{
	READING_REQUEST,
	WRITING_CGI,
	READING_CGI,
	SENDING_RESPONSE
};

// Used for readFile readDir functions
enum ReadStatus
{
	SUCCESS,	// 200
	ISFOLDER,	// 403 or 200 (autoindex)
	NOEXIST,	// 404
	NOPERMS,	// 403
	NOREG,		// 403
	TOOBIG,		// 500
	UNKNOWNERR	// 500
};

// Used in directory listing
struct FileInfo
{
	std::time_t	mtim;	// Last modified
	off_t		size;	// Size in bytes
};

// Incomplete class - WIP
//
// Contains all info pertaining to a client session
//	Objects:
// - The client session socket through which data is received and sent
//		- The socket also contains info about client identity (their address)
//		- This is useful for passing client address to CGI, logging, and rate limiting
// - Website config information: what website does this session belong to (which config to use)
// - Server config information
// - The CGI object representing the CGI call, if any
// - The Request object representing the last received request, if any
// - The Response object representing the response being sent, if any
//
//	Integral types:
// - A recv buffer
// - A send buffer
// - A send offset
// - The session's state
//		- A session is either reading a request, writing to a CGI, reading from a CGI, or sending a response
// - The session's last activity, so server can routinely cull inactive sessions
class ClientSession : public IOChannel
{
	public:

	ClientSession(const ServerConfig& serverConfig, const Config& websiteConfig, EpollInstance& epoll, WebServer& webServer, ListenSocket& lsock);
	~ClientSession();

	// Getter
	int 			getFd() const;

	// IOChannel interface
	virtual void	handleEvent(uint32_t events);
	virtual void	checkTimers(std::time_t now);

	// Request processing
	void			processRequest();

	private:

	// epoll handlers
	void			_handleEpollin();
	void			_handleEpollout();

	// Request processing
	void			_processCGI();
	void			_processGET();
	void			_processGETAutoIndex();
	void			_processPOST();
	void			_processDELETE();

	// File & Dir reading
	ReadStatus		_testFile(FileDescriptor& fd);
	ReadStatus		_readFile(const std::string& filepath, std::string& buf);
	bool			_getFileInfo(const std::string& filePath, FileInfo& fileInfo, bool& isDir);
	ReadStatus		_readDir(const std::string& dirPath, std::map<std::string, FileInfo>& files, std::map<std::string, std::time_t>& directories);

	// Directory listing
	std::string		_getDateStr(const std::time_t& date);
	std::string		_getSizeStr(const off_t& size);
	std::string		_getDisplayName(std::string fileName, size_t& charCount);
	std::string		_buildFileLine(bool isDir, const std::string& fileName, const std::time_t& date, const off_t& size);
	std::string		_buildAutoIndexPage(std::string dirPath, const std::map<std::string, FileInfo>& files, const std::map<std::string, std::time_t> directories);

	// Response building
	std::string		_getAllowedMethods(const LocationConfig* config);
	std::string		_getErrorFile(int code);
	void			_startResponse(int code, const std::string& target = "", std::string body = "");
	std::string		_getContentType(const std::string& file);
	std::string		_produceResponse(const std::string& protocol, int code, const std::string& file, const std::map<std::string, std::string>& headers, const std::string& body);

	WebServer&			_webServer;
	ClientSocket		_socket;
	CGICall*			_cgiCall;
	HTTPRequest*		_request;
	std::string			_recvBuffer;
	std::string			_sendBuffer;
	size_t				_sendOffset;
	ClientSessionState	_state;
	std::time_t			_lastActivity;
	bool				_keepAlive;
	bool				_closeAfterResponse;
};

#endif /* CLIENTSESSION_HPP */