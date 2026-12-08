## TODO

- Communicate port from listensocket to clientsession (needed for CGI)
- Figure out how to read client ip from clientsocket
- Store info in a listen socket (and clientsession) about the server name of the server being served (this might already be available in websiteConfig)
- Also store info about the hostname of the network interface the socket is listening in on, and communicate this to ClientSession
- Also store the address (gotten through `getsockname()`)

## Thoughts on how to design this class:

#### First, what is the class for?

- Holding anything that is relevant to CGI
- Managing CGI with the help of ClientSession
- Giving server loop a chance to delete it or use checktimers

#### What will be its responsibilities and operations?

##### Create and manage the pipes

Handle epoll events on the pipes and register the events for them, too

Anytime EPOLLOUT comes in, this is the object to receive the handleEvents for it.

This means THIS needs to hold the buffer for what we send to the CGI (EPOLLOUT).

Anytime EPOLLIN comes in too, this is the object to receive the event.

This means THIS needs to hold the buffer for what the CGI will send.

It should probably also decode the buffer to determine what actions need to be taken.

It should parse the buffer and detect errors too, why not.

##### Execute the fork, the dup2, the env building, the execve

Where and how does it fork? What happens in the case of a failed fork? Failed execve?

Since everything can happen right away, all of it should probably happen during construction.

In order:

1. Create pipes
2. Fork
In parent:
3. Close pipe ends
4. Register right pipe end for EPOLLOUT
5. Exit constructor and wait
In child:
3. Close pipe ends
4. Dup2 pipe ends
5. Buid environment
6. Execve

If anything fails in the child (failed close, failed dup2, failed execve...) the child sets its `gServerRunning` global to `false`, and then finishes constructing. Execution will come back to the main loop and instantly get out of it, and destroy every single registered IOChannel object (including the CGICall just registered), and then return.

If anything fails in the parent (failed pipe, failed fork) before the fork, it will throw - this will be caught upstream and trigger a 500 response.

#### What does it need for its operations?

The path of the script to execve. The path of the interpreter if there is one. The epoll instance. Some server config rules.

Then, obviously, the request. Specifically, its protocol, method, target, query, body, and all of its headers.

The body is used for sending with EPOLLOUT.

The rest is used in building the environment. It can be safely discarded once the script has been executed.

The path of the script and interpreter can also be discarded once the script has been executed.

The rest (epoll, config, body) should stay.

#### Environment

Example (exhaustive)

```
SERVER_NAME=???
SERVER_SOFTWARE=webserv/1.0
SERVER_PORT=8080
GATEWAY_INTERFACE=CGI/1.1
SERVER_PROTOCOL=HTTP/1.1
SCRIPT_NAME=/cgi-bin/app.py
```
```
REMOTE_ADDR=174.25.87.155
```
```
REQUEST_METHOD=GET
QUERY_STRING=q=a%20b
CONTENT_LENGTH=250
CONTENT_TYPE=text/plain
```
```
HTTP_HOST=example.com
HTTP_COOKIES=somecookie
HTTP_MYHEADER=myvalue
(... always prefix with HTTP_)
```

The `PATH_INFO` env var should apparently hold `any extra path information appended after the script name in the URL (e.g., /users/profile in /cgi-bin/app.py/users/profile)`, however, this makes no sense with the way I hande cgi scripts. If a client tries to call a script through `/cgi-bin/app.py/something` then I consider `app.py` to be a folder. I suppose in our case this env var will always stay empty. Note it is actually optional, so we can just omit it.

Note: I removed `PATH_TRANSLATED=./www/cgi-bin/app.py` as apparently no `PATH_INFO` means no `PATH_TRANSLATED`.

Note that `CONTENT_LENGTH` needs to be reconstructed manually for chunked requests. This is just `_body.size()`. Absent if there is no body.

`CONTENT_TYPE` is only there if there is a `Content-Type` header in the request.

`REMOTE_ADDR` is the ip address of the client. This can technically be ipv6. We have to fetch it from the information in the ClientSocket. It will have to be provided to us.

`SERVER_NAME` is one of 3 values: either the name of the server we're serving (like `www.example.com`) found in the `Host` header (which we can also send with `HTTP_HOST`), or the hostname of the interface we bound (like `localhost`, found in the config, used when we first opened sockets), OR the physical local IP address (like `127.0.0.1`, gotten with `getsockname()`. Note that `0.0.0.0` is NOT a local IP address - `getsockname()` should be used on it.

`SERVER_PORT` is the port on which we received the request. This is known in a ListenSocket object but is currently not communicated to the ClientSession in any way or form. We'll have to carry it around.

`REMOTE_HOST` is a suggested but optional env var that should hold the dns name of the client, gotten with `getnameinfo()`. However, this is not an allowed function and therefore probably out of scope for this project.

`QUERY_STRING` cuts the first `?` and must still be there even when no query is present

`PATH_TRANSLATED` is optional.

The rest of the headers are prefixed with `HTTP_`.

##### What variables to keep?

`PATH` -> very very useful especially for shebang. However don't just inherit it, but recreate it to something that makes sense for the environment. Could be a server setting. This is a basic setting `/usr/local/bin:/usr/bin:/bin`


`LANG` -> can be useful `C.UTF-8` is a good value. Can also be server setting.

Can add a string vector in server config to hold these. This makes it easy to add more.

#### Attributes

From IOChannel:

```
const ServerConfig&	_serverConfig;
const Config&		_websiteConfig;
EpollInstance&		_epoll;
bool				_pendingDelete;
```

```
_serverConfig is useful for some stuff e.g CGI timeout values and buffer limits.
_websiteConfig should not be useful, but we will determine that later.
_epoll is useful for registering events.
_pendingDelete is useful in case of any problem.
```

The object will need some more attributes

```
To hold the path of the interpreter, if any
To hold the path of the script
To hold the read end/write end of the pipe
To hold the client's IP address
```

#### Functions

virtual void	handleEvent(uint32_t events) = 0;
virtual void	checkTimers(std::time_t now) = 0;
bool			pendingDelete() const;