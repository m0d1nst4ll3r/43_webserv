## ServerConfig

- Removed legalProtocols and legalMethods (only check syntax)
- Added codeStrings, contentTypes and defaultType

## IOChannel

- Made constructor protected instead of public (better practice)
- Added private copy methods with no definition
- This affects all 3 derived classes: ClientSession, ListenSocket, CGICall

## ClientSession

- Added keepAlive attribute: needed to track whether connection should close after all requests are processed.
- handleEpollin: started cleaning up function
- Removed HTTPResponse pointer (responses are directly written into sendBuffer)
- Wrote _produceResponse private function (used for all responses)
- Wrote _getContentType private helper (used in _produceResponse)
- Started writing _startResponse501 private function

## HTTPRequest

- Renamed _path to _target
- Added _body
- Added copy methods
- Added getters and overload[] to access headers map

## Utils

- Removed 42 header
- Added toString utility template function (used in at least _startResponse in ClientSession)

## ClientSocket

- Added private copy methods with no definition
- Fixed recv to handle null bytes

## Config, LocationConfig, WebServer

- Added copy methods

## ConfigParser

- Added private constructor with no definition (non-instantiable)

## EpollInstance, FileDescriptor

- Added private copy methods with no definition

## HTTPResponse

- Completely removed class