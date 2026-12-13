## WORKING ON

Nothing c:

## TO-DO

#### Check parsing code

Local target accepted some bad stuff.

That was fixed, but double check all the rest, because it might also accept bad stuff.

Also check config file parsing. If the path after `index` has bad URI characters (like `[`), do we accept that? Which characters should we or should we not accept? We don't have to imitate RFC URI rules, it just needs to work and prevent any very bad situations.

#### Fix uploadEnabled logic in _processPOST

Check uploadEnabled _before_ doing anything else

#### Address logic error ClientSession_RequestParsing.cpp line 132/140

If anything inside `_processRequest()` throws, it might be caught by the englobing try/catch block and cause something we don't want.

The right solution might be to simply try/catch _inside_ of `_processRequest()`.

This would also be a problem anyway since we are inside of EPOLLIN handler which also has a try/catch.

#### Address more exception logic errors

If CGICall.cpp line 78 (epoll add) throws, child is left by itself and will eventually become a zombie (if it even exits). Basically impossible occurence, buuuuuut...

#### Reset errno

Anytime we use errno in a way where it's not guaranteed to have been set right before, clear its value first, or else we might catch old errno values.

#### Double check all exceptions

Verify where exceptions can happen (e.g any memory exceptions), make sure they are guarded by try/catch blocks at the right level. If the operation happens inside a session, just close the socket. If it happens inside the server loop, gracefully shut down with an error message.

If the error happens inside a session and there is still the possibility to return a 500 response, it might be interesting to try and respond 500. But this isn't a priority.

This should be ok for now, but we have to make sure.

#### Fix style differences/problems

In ways to indent class descriptions, empty functions, initializer lists, private functions/attribute names.

Fix Util header file which maybe should have a namespace.

Fix ConfigParser class which maybe should be a namespace?

ConfigParser.cpp might have no namespace functions (bad).

Check LocationParser.cpp too.

We have enums outside of namespaces. Would be good to give them a namespace so as to avoid macro collisions.

Check which includes are useless. Some header files have includes needed for their cpp files but this isn't how it should be done. A cpp should have its own includes, it should not depend on its hpp's includes. Example file: Config.hpp (vscode shows useless includes in grey).

Check which c system calls do not have `::`

#### Once the program actually runs without bugs, check the evalhub page and go through every step

- Prepare a workflow for defense day. Need to have config and scripts ready, for testing all features and proving every single detail works.
- Try running siege in advance to test performance
- Check memory usage (should not keep increasing)
- Rate limiting might be fucking useless if it ends up fucking with siege - dunno

## Optional TO-DO

#### Implement logging

This helps to debug and figure out what goes wrong and where.

#### Implement virtual hosts

To implement this, we need to change the way IOChannel stores Config.

First, IOChannel should stop holding a Config ref. Rather, ClientSession and ListenSocket should hold config vectors. At the moment of ListenSocket creation, it should memorize a vector of all the website config relevant to it. It should pass this vector to any ClientSession it spawns.

As for CGICall, it can still hold only one Config. Note: not even sure CGICall needs to hold a config at all, but we'll sort that out later.

When a request arrives and is processed, it will decide itself what config is relevant to it. It will do so with the `Host` header. If the request is 1.0, it might not have a `Host` header, in which case it defaults to the first config it finds (should be the topmost server block in config). Therefore a request should hold a config object in addition to the locationconfig it holds right now.

#### Find better name for IOChannel

#### Handle Expect (but for real)

We are returning 417 which is enough. But we could handle it fully, which would require some more work.

#### Verify HTTP protocol in parsing

Should be verified during parsing, not after request is completed.

Also delete logic in `_processRequest`

Note: this is annoying to do because HTTPRequest does not have access to `_serverConfig` so we need to make it ugly. We could skip this and keep the logic in request processing. It feels a bit wrong, but it's functional.

#### Fix the fact that HTTPRequest is retarded

It's just so stupid that it's not a public class. It really should be at this point.