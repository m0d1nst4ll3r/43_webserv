## TODO

- Make sure the throw chain is solid, inspect and complete processCGI function -> it should tell the server the new CGICall object exists

## Done

- Client ip -> had to "recode" `inet_ntop`
- Port -> made `ClientSession` hold a ref of its parent socket
- Server name -> looking at server name in config if there is one, or using `getsockname` otherwise on client socket fd (added a function for that)
- Test bin AND script -> done with new `_testFileCGI` func
- Tell webserv -> using old `addNewCGI` func which seems perfectly good

- `_startResponseCGI` done: follows same logic as regular startResponse
- `_internalRedirectCGI` done, with recursion limit
- `_parseCGIResponse` done, and it took some effort