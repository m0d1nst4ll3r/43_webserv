Summary:

- Fixed really bad `CLOEXEC` bug. File descriptors were not being set to close on exec.
- Updated `static-website-example.conf` with recent `cgi_methods` changes.

## Utils

- Rewrote `fdAddFlags` function to properly handle `FD_CLOEXEC`

## ClientSocket

- Using modified `fdAddFlags` function

## CGICall

- Using modified `fdAddFlags` function