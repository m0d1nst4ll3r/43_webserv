## General

- Modified config & contact submit form on website to not expose python script name (proves it can look good with right config)
- Added CGI and index loop tests
- Added CGI internal redirect test
- Added normal redirect test
- Fixed error page in config

## HTTPRequest

- `isCGI` now checks `_realTarget` instead of `_target`: this allows for more interesting website configs