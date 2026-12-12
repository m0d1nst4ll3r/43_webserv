This file now only contains changes for _this_ commit. For _older_ commits, check the file's history.

## Global

- Final newlines on cpp/hpp files that didn't have one due to new vscode setting (this is to fix intellisense extension with `#endif`)
- Added `_keepAlive = false` lines to ALL relevant error responses so that the connection closes when needed (and correct `Connecton` header is returned)

## HTTPRequest

- Reorganized prototypes and added comments
- Reorganized a getter in cpp
- Added `redirect` public method for ClientSession's `_internalRedirect`: only changes `_target`
- Added `hasConnectionToken` container manip function for newly added `_containerTokens` attribute
- Added `_connectionTokens` in constructors
- Touched special `_internalRedirectCGI` constructor: now keeps track of `_keepAlive`

## ClientSocket

- Reverted `recv` to old form: returns string, throws on -1
- Simplified `send` return type and parameter
- Removed enum/struct

## ClientSession

- Added `WAITING` state required for timer bookkeeping: now the default starting state
- Updated `checkTimers` to use `WAITING`
- Renamed `_closeAfterResponse` to `_keepAlive` which is more readable (logic is now inverted)

### Epoll

- Added `_cleanupAfterResponse` for resetting states after a response, registering `EPOLLIN` and peeking at buffer without waiting for `EPOLLIN`
- Radically changed `handleEvent`: now starts checking for ERRORS first, and ignores `EPOLLRDHUP`
- Changed `_handleEpollout`: simplified ClientSocket `send`, implemented state resetting cleanup function and took `_keepAlive` into account
- Radically changed `_handleEpollin`: now uses `WAITING` state to reset timer, simplified ClientSocket `recv` and clarified `recv() == 0` behavior

### Response

- Added timer reset when switching to sending state

### RequestProcessing

- Made use of new `_connectionTokens` HTTPRequest attribute to set `_keepAlive` bool
- Added `Expect` header handling: always returns `417 Failed Expectation`
- Finished writing `_processGET` function: now either uses `autoindex` OR `index`, the latter engages an internal redirect
- Added `_internalRedirect` used by `_processGET`: this internal redirect only changes request `_target` and recurses

### RequestParsing

- Removed `_completedRequest` function which was useless: `_compactRecvBuffer` is always called anyway, moved state reset operations to `_cleanupAfterResponse`
- Added many `_keepAlive = false` lines to make sure parse errors close the connection
- Added timer resets when moving from reading headers to reading body

### CGI

- `_internalRedirectCGI` now keeps track of `_keepAlive`
- Fixed local target path verification which was wrong
- Simplified header name verification (removed loop)
- Added timer reset when switching to sending state

## HTTPRequestParser

- Rewrote character validity check for URI