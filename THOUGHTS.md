## TO-DO

Some of this stuff might have started being worked on on other branches.

#### Use new _connectionTokens in _processRequest to determine if keep-alive or not

Current code uses a basic `close` or `keep-alive` logic without accounting for `,` separated list.

#### Double check actions on response sent

When a response is fully sent and we don't instantly close the connection (keep-alive), we need to reset a bunch of stuff.

- `_cgiCall` has already been cleared
- `_recurseLevel` needs to be reset to `0`
- `_closeAfterResponse` reset to `false`
- `_lastActivity` reset to now
- `_state` reset to `READING_REQUEST`
- `_sendOffset` reset to `0`
- `_sendBuffer` cleared
- `_request` deleted and reset to `0`
- all 4 parsing attributes reset to `0`
- `_currentChunkSize`
- `_currentChunkRead`
- `_receiveOffset`
- `_expectedBodyLength`

#### Connection header check 400

And build _connectionTokens vector during parsing.

#### Correct GET read errno checking

We might be checking errno if read fails, delete that (just return bland 500)

#### Correct GET file test

Should probably test read access with `access`, not just `stat`

#### Reset errno

Anytime we use errno in a way where it's not guaranteed to have been set right before, clear its value first, or else we might catch old errno values.

#### Check checkTimers functions

For ClientSession - make sure they do things right.

#### Decide if we keep ReceiveStatus and ReceiveResult in ClientSession

Yes, for now. Just too lazy to hunt and change all that would need changing.

#### Make index file do an internal redirect

This is apparently the way nginx does it and we will have to do internal redirects for CGI anyway so might as well do it right.

This allows an index file to actually be a CGI script.

This would have to make sure we preserve the original headers and query string, unlike a CGI internal redirect which _doesn't_.

#### Implement CGI recursion (internal redirect)

When implementing CGI, implement a way for a CGI script to restart request processing with an internal redirect. This should re-create the request from scratch with a `GET`, same protocol,  new target with a potential query, and no particular headers or body.

There should be a cgiRecurseLimit of, for example, 10.

#### GET Request processing

The logic is written but a few things remain:

- Index file does not resolve to real path, will do this with internal redirect
- Index file does not do an internal redirect. This would have to be its own code. Also used for CGI internal redirect. This would change the way we handle a failed open/read on the index file (currently go on to directory listing).

#### Make sure _closeAfterResponse is set correctly

- In request parsing, too

#### Handle Expect

- At least return the right error type if we do not want to bother handling it

#### Write response logic (EPOLLOUT)

- Some of it is already written but might not be complete
- Are we properly managing connection state (keep-alive, close)?
- Are we properly resetting everything that needs to be reset in case of keep-alive?

#### Double check all exceptions

Verify where exceptions can happen (e.g any memory exceptions), make sure they are guarded by try/catch blocks at the right level. If the operation happens inside a session, just close the socket. If it happens inside the server loop, gracefully shut down with an error message.

If the error happens inside a session and there is still the possibility to return a 500 response, it might be interesting to try and respond 500. But this isn't a priority.

This should be ok for now, but we have to make sure.

#### Write startResponse function for CGI

There are 4 types of outcomes to a CGI:

1. Invalid Syntax

In this case, just return a 502 response. This is the easiest case. This happens because the CGI responded with bad syntax, or illegal header/body combinations.

2. HTTP Redirection - Basic

Extremely easy case.

The CGI returns _only_ a `Location` header with an address that is not local, with _nothing_ else. No body, no `Status`. The server then handles the redirection itself with a `302`.

3. CGI Document

Easy case.

The CGI returns headers and a body. The CGI response is just transmitted as-is, provided it is valid. (see 1.)

If the headers contain `Location`, it has to be an absolute URL (e.g `http://example.com`, or it is an internal redirect), and there _must_ be a `Status` header with a `3xx` code, and a body (or it is a basic Client Redirection, see #2).

The `Status` header tells us what code to return (its value is checked), or in its absence, return `200 OK` (in the absence of `Location`). Any `Content-Length` header should be discarded and reconstructed. Some headers like `Connection` should not be included (a CGI does not tell the server how to handle the connection).

4. Internal redirect

This is the hardest (but still easy if done well) case. The CGI returns a `Location` header (and ONLY that one) with no body and a local address (e.g `/img/cat.png?q=2`).

The request needs to be regenerated from this data and processed once more. It _can_ be another CGI. There is a chain limit (currently 10).

Conclusion:

Response #1 is a simple error response. Response #2 is a simple `302`. Response #3 is whatever the script says, and is the special case where we need a special response production because we don't want to overwrite `Content-Type` or find a status description ourselves.

Response #4 just restarts a request and does not even touch the response part of the code.

Response #3 is the only special case and requires in-depth knowledge of exactly what can be included in a CGI response and how to handle `Content-Type`, `Content-Length`, `Connection`, and other important headers.

#### Fix style differences/problems

In ways to indent class descriptions, empty functions, initializer lists, private functions/attribute names.

Fix Util header file which maybe should have a namespace.

Fix ConfigParser class which maybe should be a namespace?

ConfigParser.cpp might have no namespace functions (bad).

Check LocationParser.cpp too.

We have enums outside of namespaces. Would be good to give them a namespace so as to avoid macro collisions.

Check which includes are useless. Some header files have includes needed for their cpp files but this isn't how it should be done. A cpp should have its own includes, it should not depend on its hpp's includes. Example file: Config.hpp (vscode shows useless includes in grey).

Check which c system calls do not have `::`

#### Handle recv 0 return

Haven't decided how yet.

Line 17 in ClientSession_Epoll.

```
else if (result.status == ClientSocket::RECEIVE_CLOSED)
			_pendingDelete = true;
```

For now we close the session entirely, which is very bad.

#### EPOLLRDHUP should not close socket

This is linked to recv 0 problem.

It could be a valid "I'm done sending" by the client and IF we have a full request, we should serve it first. `EPOLLRDHUP` just notifies us that the connection should be close afterwards, not keep-alive.

Since these are bitmasks, we should probably FIRST handle `EPOLLERR EPOLLHUP` in which case we just close, SECOND handle `EPOLLIN EPOLLOUT`, and LAST handle `EPOLLRDHUP` in which case we will close the moment we are done serving all requests still in buffer or processing.


## Optional TO-DO

#### Implement logging

This helps to debug and figure out what goes wrong and where.

#### Implement virtual hosts

To implement this, we need to change the way IOChannel stores Config.

First, IOChannel should stop holding a Config ref. Rather, ClientSession and ListenSocket should hold config vectors. At the moment of ListenSocket creation, it should memorize a vector of all the website config relevant to it. It should pass this vector to any ClientSession it spawns.

As for CGICall, it can still hold only one Config. Note: not even sure CGICall needs to hold a config at all, but we'll sort that out later.

When a request arrives and is processed, it will decide itself what config is relevant to it. It will do so with the `Host` header. If the request is 1.0, it might not have a `Host` header, in which case it defaults to the first config it finds (should be the topmost server block in config). Therefore a request should hold a config object in addition to the locationconfig it holds right now.

#### Find better name for IOChannel

#### After a response is fully sent, we should not blindly go back to reading request state

Because the buffer might hold an entire request (or several), and we shouldn't be waiting for something while we have a request sitting in buffer.

The way to do this is that buffer checking (for `\r\n\r\n` etc...) should be its own independent function called both after a `recv` but also after having sent back a full response (without `recv`).

#### Once the program actually runs without bugs, check the evalhub page and go through every step

- Prepare a workflow for defense day. Need to have config and scripts ready, for testing all features and proving every single detail works.
- Try running siege in advance to test performance
- Check memory usage (should not keep increasing)
- Rate limiting might be fucking useless if it ends up fucking with siege - dunno

## Request parsing thoughts

#### Why ReceiveStatus and ReceiveResult?

When calling recv, we have had an EPOLLIN just before. The recv call can either:
a. Succeed with >= 1 return (read at least one byte)
b. Fail with -1 return
c. "Succeed" with 0 return

When it succeeds, we read the bytes and jump to next state if needed.

When it fails with -1, we want to just close the connection, because some unexpected error happened on the socket. We don't even build a response, because the socket is compromised, just close and that's it.

When it "succeeds" with 0, it just means there was nothing to read. Why? We just received EPOLLIN, clearly there WAS something to read. This is also an unexpected error, so we will also just close the socket and that's it.

The socket recv() function should just notify of an error (-1 or 0), it doesn't need to discriminate.