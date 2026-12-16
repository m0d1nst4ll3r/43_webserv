# Documentation

## Intro

Webserv is a very basic linux web server that can serve static websites and execute CGI scripts.

It does not implement any rate limiting or virtual hosting. Two different websites cannot listen to the same interface/port combination.

It handles the `GET`, `HEAD`, `POST` and `DELETE` methods, as well as `HTTP/1.0` and `HTTP/1.1`. It handles keep-alive connections.

The server is configured with a file. Run it with:

```
./webserv <config_file>
```

Stop it with any interrupt signal such as `Ctrl+C`.

## Config

> See `config.conf` example file.

The server is configured with instruction lines residing in `server` or `location` blocks.

Each line must end with `;`.

Each block is defined with one or more keywords followed by enclosing `{}` brackets.

Each `server` block defines its own website.

Each `location` block defines rules within a specific location of a website.

### Server block instructions

Define this block with:

```
server {
	...
}
```

#### `listen`: Interface/Port pair

**Mandatory**, at least one

`listen <hostname>:<port>`

`<hostname>`: any resolvable hostname such as `localhost`, or any interface ip address such as `127.0.0.1`.

`<port>`: any number between 1,024 and 65,535 - the port has to be available.

Defines on which interface/port pair this server will listen.

#### `server_name`: Server hostname

**Optional**, only one

`server_name <name_string>`

Defines server hostname (reminder: virtual hosting is not implemented).

#### `root`: Root folder

**Mandatory**, only one

`root <root_folder>`

Defines where the root folder from which the server fetches files.

Can be absolute `/www/example` or relative `./www/example`.

Does not need to end with a trailing `/`.

#### `index`: Default index page

**Optional**, only one

`index <index_file_path>`

Defines which fallback file the server will try to serve if a client requests a folder.

Fallback file is always fetched relative to location root, if there is one, or server root if there isn't.

Can be a path, such as `index index/index.html`

Trumped by the location-specific `index` directive.

#### `client_max_body_size`: Client message limit

**Optional**, only one

`client_max_body_size <bytes>`

`<bytes>`: optionally formatted with `k`, `M`, `G` (case-insensitive) such as `50M`.

Limits how much data clients can send through the body of a request.

Cannot be higher than the server default of 50M.

If absent or too big, the server default is used.

#### `error_page`: Default error pages

**Optional**, only one per error

`error_page <code> <error_page_path>`

`<error_page_path>`: absolute or relative path, e.g `./www/errors/404.html` (does not follow `root`)

Defines custom error pages for specific errors.

### Location block instructions

Define this block with:

```
location <location_path> {
	...
}
```

`<location_path>`: any absolute path - this can define files as well as folders

You can escape special characters like spaces by enclosing the location path in double quotes `""`.

Example: `location "/my img" { ... }`

See config details for further info on location path resolving.

#### `root`: Location alias

**Optional**, only one

`root <root_folder>`

Works much like server `root` directive. Can be absolute `/www/example` or relative `./www/example`.

Trumps server `root` directive.

This works like an `alias`, meaning that location `/img` with root `./www/files` will resolve request target `/img/logo.png` to `./www/files/logo.png`

#### `allowed_methods`: Method restrictions

**Optional**, only one

`allowed_methods <method>`

`<method>`: space separated list of `GET`, `HEAD`, `POST`, `DELETE` - can be empty to disallow any method.

Defines which methods are accepted or rejected for this location.

If absent, defaults to only accepting `GET`.

#### `cgi_methods`: CGI method restrictions

`cgi_methods <method>`

`<method>`: space separated list of `GET`, `HEAD`, `POST`, `DELETE` - can be empty to disallow any method.

Defines which methods lead to CGI execution. If a method is allowed by `allowed_methods` but not by `cgi_methods`, it will lead to a static resource.

CGI methods have to also be allowed, or they will not be considered.

#### `upload_enabled`: File upload authorization

**Optional**, only one

`upload_enabled <on/off>`

Defines whether clients can upload files in this location, granted that `POST` is allowed. Defaults to `off`.

#### `delete_enabled`: File delete authorization

**Optional**, only one

`delete_enabled <on/off>`

Defines whether clients can delete files in this location, granted that `DELETE` is allowed. Defaults to `off`.

#### `index`: Default index page

**Optional**, only one

`index <index_file_path>`

Defines which fallback file the server will try to serve if a client requests a folder _for this location_.

Fallback file is always fetched relative to location root, if there is one, or server root if there isn't.

Can be a path, such as `index index/index.html`

Trumps the server-defined global `index` directive.

Mutually exclusive with `autoindex` directive (choose one or the other).

#### `autoindex`: Directory listing

**Optional**, only one

`autoindex <on/off>`

Defines whether to use _directory listing_ for requests targetting this location.

Mutually exclusive with location `index` directive (choose one or the other).

#### `return`: Redirection

**Optional**, only one

`return <code> <target_location>`

`<code>`: any 301/302/303/307/308 redirect code

`<target_location>`: any string

Sets location to auto-redirect to another location.

If this is set, no other directive should be used.

#### `cgi_extension`, `cgi_path`: CGI script

**Optional**, one of each

`cgi_extension <file_extension>`

`cgi_path <bin_path>` (optional)

`<file_extension>`: any file extension starting with dot e.g `.py`

`<bin_path>`: absolute or relative path e.g `/usr/bin/python3`

Defines a cgi file extension - all files of this extension in this location will be executed.

If a binary is defined, it will be used to execute the CGI files.

Only one extension/path can be defined per location.

## Config - details

### Location path resolving

If a location block targets a file, it affects that file only.

If a location block targets a folder, it affects the folder, any files inside, and any sub-folders recursively.

Example:

```
GET /folder/img/file.png

location /			-> Match
location /folder/		-> Match
location /folder/img		-> Match
location /folder/img/		-> Match
location /folder/img/file.png	-> Match
location /folder/img/file.png/	-> No match
location /folder/img/file	-> No match
location /contact		-> No match
```

If several matching locations exist for a target, the longest one is chosen (in this case, `/folder/img/file.png`).

### Location root

If a `root` directive is found inside a `location` block, it acts more like an `alias`. The `<location_path>` found inside of the URI will be replaced by the `<root_path>`.

Example:

```
Config:

location /img {
   root ./www;
}

Request:

GET /img/logo.png

Result:

./www/logo.png
```

Be careful to match the presence or absence of a trailing `/` in `<location_path>` and `<root_path>`.

Replacing the location in the example with `location /img/` without changing `root` will produce `./wwwlogo.png` since the trailing `/` will also be replaced.

### Server hostname, interface/port pair

Since virtual hosting is not implemented, several servers cannot listen on the same interface/port pair. The server hostname is still useful for other tasks, such as CGI, but not mandatory.

One server can listen on several interface/port pairs. Use as many `listen` directives as you need.