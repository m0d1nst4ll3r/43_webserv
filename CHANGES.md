## DOC.md

- Fixed description of `allowed_methods`: it is space separated, not comma separated

## Static website example

- Modified contact form to send a POST request to a python script to test CGI
- Implemented submit.py to test CGI

## CGICall

- Fixed an issue with CGI logic never reaching `read() == 0` - now using `EPOLLHUP` to get there

- Fixed an issue with `waitpid` being called after `_childExited` had already been set to true, forcing a `-1` return

- Fixed an issue with a `0` script return not checking if `_doneReading`, causing a logic dead-end

- Fixed missing `toString` call when adding `CONTENT_LENGTH`

- Fixed `argv` building being completed out of order, causing memory errors

- Moved some comments around to better reflect what they comment on

## WebServer

- Added `_returnValue` attribute

- Added getter for `_returnValue`

- Set `_returnValue` to 127 in the case that `execve()` fails and child has to exit through `setStop()`

- Fixed that `setStop()` set `gServerRunning` to `true` instead of `false`

## main.cpp

- Now uses WebServer's `_returnValue` for returning

## ClientSocket

- Changed EpollInstance to be reference instead of pointer (no need for pointer, this is simpler)