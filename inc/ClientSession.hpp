#ifndef CLIENTSESSION_HPP
#define CLIENTSESSION_HPP

#include "IOChannel.hpp"
#include "ClientSocket.hpp"
#include <sys/types.h>
#include <stdint.h>
#include <ctime>
#include <map>
#include <vector>
#include <string>

class ClientSocket;
class FileDescriptor;
class HTTPRequest;
class CGICall;
class ListenSocket;
class WebServer;
class EpollInstance;
class Config;
class ServerConfig;
class LocationConfig;

enum ClientSessionState
{
	WAITING,
	READING_REQUEST,
	READING_BODY,
	READING_CHUNK_SIZE,
	READING_CHUNK_DATA,
	READING_CHUNK_CRLF,
	READING_CHUNK_TRAILERS,
	WAITING_CGI,
	SENDING_RESPONSE
};

// Used for readFile readDir functions
enum FileStatus
{
	SUCCESS,		// 200
	ISFOLDER,		// 403 or 200 (autoindex)
	NOEXIST,		// 404
	NOPERMS,		// 403
	NOREG,			// 403
	TOOBIG,			// 500
	UNKNOWNERR		// 500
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

	// CGI interface
	void	notifyCGIFailure(int code);
	void	notifyCGISuccess(std::string cgiResponse);

	private:

	// epoll handlers
	void	_handleEpollin();
	void	_handleEpollout();
	void	_cleanupAfterResponse();

	// Request parsing
	void	_processBufferedRequests();
	bool	_processRequestHeaders();
	bool	_processRequestBody();
	bool	_processChunkSize();
	bool	_processChunkData();
	bool	_processChunkCRLF();
	bool	_processChunkTrailers();
	void	_compactRecvBuffer();
	bool	_check_size_recv(std::size_t separator);
	void	_completeRequest();

	// Request processing
	void			_processCGI();
	void			_processGET();
	void			_processPOST();
	void			_postFileAlreadyExist(const std::string& filePath, const std::string& body);
	FileStatus		_fileDelete();
	void			_processDELETE();
	void			_processRequest();
	void			_internalRedirect(const std::string& path);

	// File & Dir reading
	FileStatus		_testFileCGI(const std::string& scriptPath, const std::string& binPath);
	FileStatus		_testFilePost(const std::string& filePath);
	FileStatus		_readFile(const std::string& filepath, std::string& buf);
	bool			_getFileInfo(const std::string& filePath, FileInfo& fileInfo, bool& isDir);
	FileStatus		_readDir(const std::string& dirPath, std::map<std::string, FileInfo>& files, std::map<std::string, std::time_t>& directories);

	// Directory listing
	std::string		_buildAutoIndexPage(std::string dirPath, const std::map<std::string, FileInfo>& files, const std::map<std::string, std::time_t> directories);
	void			_processGETAutoIndex();

	// Response building
	std::string		_getAllowedMethodsStr(const LocationConfig* config);
	std::string		_getErrorFile(int code);
	std::string		_produceDefaultErrorPage(int code);
	void			_startResponse(int code, const std::string& target = "", std::string body = "");
	std::string		_getContentType(const std::string& file);
	std::string		_produceResponse(const std::string& protocol, int code, const std::string& file, const std::map<std::string, std::string>& headers, const std::string& body);

	// CGI response processing
	bool			_parseCGIResponse(const std::string& cgiResponse, std::vector<std::pair<std::string, std::string> >& headers, std::string& body);
	void			_internalRedirectCGI(const std::string& target);
	void			_startResponseCGI(const std::vector<std::pair<std::string, std::string> >& headers, const std::string& body);

	std::size_t			_currentChunkSize;
	std::size_t			_currentChunkRead;
	std::size_t			_recvOffset;
	size_t				_expectedBodyLength;
	WebServer&			_webServer;
	const Config&		_websiteConfig;
	ClientSocket		_socket;
	const ListenSocket&	_parentSocket;
	CGICall*			_cgiCall;
	HTTPRequest*		_request;
	std::string			_originMethod;
	std::string			_recvBuffer;
	std::string			_sendBuffer;
	size_t				_sendOffset;
	ClientSessionState	_state;
	std::time_t			_lastActivity;
	bool				_keepAlive;
	int					_recurseLevel;
};

#endif /* CLIENTSESSION_HPP */
