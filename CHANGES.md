## General

- Added `DOC.md` documentation file
- Removed empty line in `Makefile`
- Implemented default config file in `main.cpp` (subject asks for this)
- Added example static website files and config to test server

## WebServ

- Added "Server is online" print, because it felt bad not to know what was happening

## ClientSession

- Fixed a bad bad segfault in `_startResponse`

It is possible to get here without a request, e.g because of a request parsing error.

- Restored `_completeRequest` function

Misread the switch logic. `_compactRecvBuffer` wasn't getting called at all. Restored its call.

- Added temporary print and ugly `iostream` include to see what requests we are processing