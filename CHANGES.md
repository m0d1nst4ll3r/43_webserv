## ServerConfig

- Removed legalProtocols and legalMethods (only check syntax)
- Added codeStrings, contentTypes and defaultType
- Changed ordering of headerLineMaxLength to be more logical
- Added defaultMethods vector
- Added fileMaxLength
- Added cgiBaseEnv used in cgi env building
- Added serverSoftware set to "webserv/1.0" for default error pages and CGI

## IOChannel

- Made constructor protected instead of public (better practice)
- This affects all 3 derived classes: ClientSession, ListenSocket, CGICall
- Moved _websiteConfig attribute ownership from IOChannel to ListenSocket + ClientSession because CGICall did not need it

## CGICall

- Added setPendingDelete public function needed by ClientSession
- Added _buildEnv private function to build CGI env
- Added _transformToCharP private function to transform vectors to execve-compatible data structure
- Added attributes: 2 Pipes, 2 buffers (send, recv), 1 offset (send)
- Writing constructor (needs pid logic)
- Writing handleEvent
- Writing checkTimers

## Pipe

- New class: works like FileDescriptor but fd attributes are private (cannot make them const)
- This class is used by CGICall
- Opens a pipe (non blocking, cloexec) on construction, throws on fail
- Destructor closes open fd's
- Can manually close fd's
- Getters for fd's (dumb: returns -1 if closed)

## ClientSession

- Organized code in several `.cpp` files: AutoIndex, Epoll, IO, RequestParsing, RequestProcessing, Response
- Fixed ClientSessionState enum not to use typedef (useless in C++)
- Added `keepAlive` attribute: needed to track whether connection should close after all requests are processed.
- Added `closeAfterResponse` attribute: decides whether the connection will close right after the next response. Set when receiving or sending a `Connection: close`, or set for `HTTP/1.0` if no `Connection: keep-alive`.
- `handleEpollin`: started cleaning up function
- Moved _websiteConfig attribute ownership from IOChannel to ListenSocket + ClientSession because CGICall did not need it

### Request processing

- Writing 4 `_process...` CGI/GET/POST/DELETE functions to process requests

### Response building

- Removed `HTTPResponse` pointer (responses are directly written into sendBuffer)
- Added `_produceResponse` private function (used for all responses)
- `_produceResponse` logic updated to sometimes omit `Content-Length` header
- Added `_getContentType` private helper (used in `_produceResponse`)
- Added `_getAllowedMethods` used in error 405
- Added `_startResponse` private function that starts all non-CGI responses
- Added `_produceDefaultErrorPage` for default error pages

### File reading

- Added `_readFile` and `_testFile` functions with `FileStatus` enum

### AutoIndex

- Added `FileInfo` struct for directory listing
- Added private functions: `_getFileInfo` `_readDir` `_getDateStr` `_getSizeStr` `_getDisplayName` `_buildFileLine` `_buildAutoIndexPage` for directory listing
- Added `_processGETAutoIndex` private function for directory listing

## HTTPRequest

### New functions

- Added copy methods
- Added getters
- Made getters return const ref
- Ported `appendBody` from request parsing - needed to manipulate body
- Ported `hasHeader` and `getHeader` from request parsing to manipulate headers
- Added `_decodeTargetPath`, `_normalizePath`, `_checkPercent`, `_decodePercent` private functions to split a URI into target/query, decode percent encoding, and normalize the path. Will eventually move to `RequestParser`
- Added `resolveLocation` function to fetch the request's `LocationConfig` used in request processing and error 405 (also returns config for convenience)
- Added `resolveRealTarget` function to resolve real target path thanks to `root` directive
- Added `isCGI` function to test whether the path and location config resolve to a dynamic resource
- Added `isAutoIndex` function to test whether the request location has autoindex on

### New attributes

- Renamed `_path` to `_target`
- Added `_query` (path will be split)
- Added `_body`
- Added `_config`
- Added `_realTarget`

## ListenSocket

- Moved _websiteConfig attribute ownership from IOChannel to ListenSocket + ClientSession because CGICall did not need it

## WebServer

- Fixed logical error in deletion loop
- Added setStop public function used by CGI forked child process if execve fails

## Utils

- Added toString utility template function (used in at least _startResponse in ClientSession)
- Added htod function (hex to dec)
- Added toUpper function for getting uppercase version of string

## ClientSocket

- Fixed recv to handle null bytes
- Added setNone() epoll management function while waiting for CGI (can still receive EPOLLERR etc)

## LocationParser, LocationConfig, Config, ConfigParser, Utils

- Removed 42 header

## Config, LocationConfig

- Added copy methods

## ConfigParser

- Added private constructor with no definition (non-instantiable)

## General

- Added private copy methods with no definition to any class that should never be copied: FileDescriptor, EpollInstance, IOChannel, WebServer
- Completely removed HTTPResponse class
- Removed many useless includes, some replaced by forward class declarations