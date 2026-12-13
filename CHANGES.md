## ClientSession

### CGI

- Added try/catch around `CGICall` construction.

Previously, if construction threw, the catch would not produce a `500` response (it would produce `400` which itself is a request parsing exception logic error, but if not for that, it would just close the session which is even worse).

Additionally, if `addNewCGI` threw, the object would not be properly notified that its operations were now useless. It would still time out properly, but if the ClientSession went away for any reason, there would be a segfault.

There remains a logic bug that if epoll `add` throws inside `CGICall` construction, the child can be left hanging while we lose the pid.

- Added CGICall handling in destructor

Not strictly useful if I read the logic correctly, but always a good fallback.

Additionally set the cgi pointer to `0` on `EPOLLERR` (and whenever emergency stop is called) to guard against possible segfault.

### Epoll

- Added `EPOLLHUP` to `EPOLLERR` error handling. This was an oversight.

## CGICall

- Added state guards to `EPOLLIN` and `EPOLLOUT` handling

The logic could have been that it is impossible to get into these clauses without being in the right state, but this logic is thrown out the window when you consider that an earlier event handling from `ClientSession` can set state to `TERM` while an `EPOLLIN` or `EPOLLOUT` is waiting to be handled. This happens even though we closed the pipe ends, because epoll `wait` has already produced its list of events.

Have to always remember that `handleEvent` is random order.