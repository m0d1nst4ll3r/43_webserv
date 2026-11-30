## ServerConfig

- Removed legalProtocols and legalMethods (only check syntax)

## IOChannel

- Made constructor protected instead of public (better practice)
- Added private copy methods with no definition
- This affects all 3 derived classes: ClientSession, ListenSocket, CGICall

## ClientSession

- Added keepAlive attribute: needed to track whether connection should close after all requests are processed.
- handleEpollin: started cleaning up function
- Removed HTTPResponse pointer (responses are directly written into sendBuffer)

## HTTPRequest

- Renamed _path to _target
- Added _body
- Added copy methods
- Added getters and overload[] to access headers map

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