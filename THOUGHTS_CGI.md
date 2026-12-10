## TODO

- Communicate port from listensocket to clientsession (needed for CGI)
- Store info in a listen socket (and clientsession) about the server name of the server being served (this might already be available in websiteConfig)
- Also store info about the hostname of the network interface the socket is listening in on, and communicate this to ClientSession
- Also store the address (gotten through `getsockname()`)
- Make sure the throw chain is solid, inspect and complete processCGI function -> it should tell the server the new CGICall object exists

## Done

- Client ip -> had to "recode" `inet_ntop`