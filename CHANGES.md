Summary:

- Added 42 test files - these fail for now, but this is why we are implementing `HEAD` and `cgi_methods`
- Implemented `HEAD` method - this required a new `_originMethod` attribute
- Half-implemented `cgi_methods` config directive (config parsing half not done)

## General

- Modified config & contact submit form on website to not expose python script name (proves it can look good with right config)
- Added CGI and index loop tests
- Added CGI internal redirect test
- Added normal redirect test
- Fixed error page in config
- Added 42 testing files (config, www, two binaries)

## ServerConfig

- Added `HEAD` to list of handled methods

## HTTPRequest

- `isCGI` now checks `_realTarget` instead of `_target`: this allows for more interesting website configs

## LocationConfig

- Added `cgiMethods` vector for holding new directive

## ClientSession

- Added `_originMethod` string - this holds the method of the very first request in the case that we recurse with CGI (which rewrites the request with `GET` and forgets the old method)

### RequestProcessing

- Using `cgiMethods` to determine if a method should trigger CGI
- `HEAD` now branches to `_processGET` (it is the exact same logic, just skipping body in response)

### Response

- `HEAD` now disallows any body, this just means we skip appending the body for `HEAD`, but we keep `Content-Length` as-is

### CGI

- Made sure that `HEAD` responses will never contain a body, but keep their `Content-Length`, same as in regular response