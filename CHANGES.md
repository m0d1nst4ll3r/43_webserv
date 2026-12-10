## ServerConfig

- Removed `legalProtocols` and `legalMethods` (we only check syntax now)
- Added `codeStrings`, `contentTypes` and `defaultType` for response building
- Changed ordering of `headerLineMaxLength` to be more logical
- Added `defaultMethods` vector
- Added `fileMaxLength`
- Added `cgiBaseEnv` used in cgi env building
- Added `serverSoftware` set to "webserv/1.0" for default error pages and CGI
- Added `msServerLoopTimeout` value for epoll wait
- Added 3 CGI timeout values `cgiExecutionTime`, `cgiKillTime` and `cgiKillWaitTime`
- Renamed `cgiResponseMaxLength` (lowercase cgi)

## IOChannel

- Made constructor protected instead of public (better practice)
- This affects all 3 derived classes: ClientSession, ListenSocket, CGICall
- Moved _websiteConfig attribute ownership from IOChannel to ListenSocket + ClientSession because CGICall did not need it

## CGICall

- Added `setPendingDelete` public function needed by `ClientSession`
- Added `_buildEnv` private function to build CGI env
- Added `_transformToCharP` private function to transform vectors to execve-compatible data structure
- Added attributes: 2 Pipes, 2 buffers (send, recv), 1 offset (send)
- Added attributes: pid, state, startTime, two state bools, clientSession ref
- Added `handleEvent`
- Added `checkTimers`, also handles `waitpid`
- Added write and read private functions (to/from CGI)
- Added error and success private functions that communicate with `ClientSession`
- Added a state enum for state machine
- Rough logic is `WRITING` -> `READING` -> `TERM` -> `KILL`
- When two state bools are `true`, CGI task is successful
- Timeout escalates to `SIGTERM` then `SIGKILL` then gives up on `waitpid`

## Pipe

- New class: works like FileDescriptor but fd attributes are private (cannot make them const)
- This class is used by CGICall
- Opens a pipe on construction, throws on fail
- Does not change flags
- Destructor closes open fd's
- Can manually close fd's
- Getters for fd's (dumb: returns -1 if closed)

## ClientSession

- Organized code in several `.cpp` files: `AutoIndex`, `Epoll`, `IO`, `RequestParsing`, `RequestProcessing`, `Response`, `CGI`
- Fixed ClientSessionState enum not to use typedef (useless in C++)
- Added `keepAlive` attribute: needed to track whether connection should close after all requests are processed.
- Added `closeAfterResponse` attribute: decides whether the connection will close right after the next response. Set when receiving or sending a `Connection: close`, or set for `HTTP/1.0` if no `Connection: keep-alive`.
- `handleEpollin`: started cleaning up function
- Moved `_websiteConfig` attribute ownership from `IOChannel` to `ListenSocket` + `ClientSession` because `CGICall` did not need it

### Request parsing

- Ported code from request parser branch to `Epoll` subfile, `EPOLLIN` logic changed
- `ClientSessionState` enum updated to reflect parsing states (such as `READING_CHUNK_SIZE`)
- `ClientSessionState` two CGI states merged into one `WAITING_CGI`

### CGI

- Added logic to clear `CGICall` object in case of socket error while `WAITING_CGI`
- Added `notifyCGIFailure` and `notifyCGISuccess` that `CGICall` uses to communicate to `ClientSession`
- Working on `notifyCGISuccess`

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
- Epoll wait now uses server config timeout value

## Utils

- Added `toString` utility template function
- Added `toHexDigit` function
- Added `toUpper` function for getting uppercase version of string
- Added `formatIPv4` and `formatIPv6` functions to recode a lighter version of `inet_ntop`
- Added `fdAddFlags` that calls `fcntl` but makes sure to `F_GETFL` before `F_SETFL` to preserve flags

## ClientSocket

- Changed `recv` completely and added `ReceiveResult` and `ReceiveStatus` while porting request parsing
- Added `setNone` epoll management function while waiting for CGI (can still receive `EPOLLERR` etc)
- Added `getIPAddress` getter essentially a recoded, lighter `inet_ntop`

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