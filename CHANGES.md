## ServerConfig

- Removed legalProtocols and legalMethods (only check syntax)
- Added codeStrings, contentTypes and defaultType
- Changed ordering of headerLineMaxLength to be more logical
- Added defaultMethods vector
- Added fileMaxLength

## IOChannel

- Made constructor protected instead of public (better practice)
- Added private copy methods with no definition
- This affects all 3 derived classes: ClientSession, ListenSocket, CGICall

## ClientSession

- Organized code in several `.cpp` files: AutoIndex, Epoll, IO, Request, Response
- Fixed ClientSessionState enum not to use typedef (useless in C++)
- Added `keepAlive` attribute: needed to track whether connection should close after all requests are processed.
- Added `closeAfterResponse` attribute: decides whether the connection will close right after the next response. Set when receiving or sending a `Connection: close`, or set for `HTTP/1.0` if no `Connection: keep-alive`.
- `handleEpollin`: started cleaning up function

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
- Added getters and overload[] to access headers map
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

## WebServer

- Fixed logical error in deletion loop

## Utils

- Added toString utility template function (used in at least _startResponse in ClientSession)
- Added htod function (hex to dec)

## ClientSocket

- Added private copy methods with no definition
- Fixed recv to handle null bytes

## LocationParser, LocationConfig, Config, ConfigParser, Utils

- Removed 42 header

## Config, LocationConfig, WebServer

- Added copy methods

## ConfigParser

- Added private constructor with no definition (non-instantiable)

## EpollInstance, FileDescriptor

- Added private copy methods with no definition

## HTTPResponse

- Completely removed class