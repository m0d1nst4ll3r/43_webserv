_This project has been created as part of the 42 curriculum by rapohlen and ltourbe._

# Webserv, a 42 common core project

[Subject](https://cdn.intra.42.fr/pdf/pdf/222787/en.subject.pdf)

### Description

Webserv is a basic C++98 web server that can be configured, can serve multiple websites, handles GET/HEAD/POST/DELETE requests, HTTP/1.1, and CGI. It does not implement virtual hosting.

### Instructions

Use it with:

```
./webserv [configuration file]
```

In the absence of a configuration file, the default config.conf file is used.

#### Config Syntax

Example config

```
server {
	listen	localhost:8080;
	listen	localhost:8081;
	root	./www/example;
	index	index.html;

	location / {
		allowed_methods	GET;
	}

	location /blog {
		allowed_methods	GET POST DELETE;
		cgi_methods		GET POST DELETE;
		index			index.php;
		cgi_extension	.php;
	}

	location /contact {
		return	301		/submit;
	}

	location /img {
		allowed_methods	GET POST DELETE;
		upload_enabled	on;
		delete_enabled	on;
	}

	location /submit {
		allowed_methods	POST;
		cgi_methods		POST;
		root			./www/example/submit.py;
		cgi_extension	.py;
		cgi_path		/usr/bin/python3;
	}
}
```

#### Testing

Commands to check server memory/fd before, during, after tests:

```sh
# Get PID
pgrep -f webserver
# Check file descriptors
lsof -p <PID>
# Check process memory live
pidstat -r -p <PID> 1
```

Test commands:

```sh
# Execute some siege tests
# 250 requests one-shot
siege -c 50 -r 5 http://localhost:8080
# 20 concurrent clients for 1 minute
siege -b -c 20 -t 1M http://localhost:8080
# 200 concurrent clients for 1 minute
siege -b -c 200 -t 1M http://localhost:8080
```

See DOC.md for specifics.

### Resources

[MDN HTTP Overview](https://developer.mozilla.org/en-US/docs/Web/HTTP/Guides/Overview) and further documentation pages

[RFC editor](https://www.rfc-editor.org/) mainly with `RFC 9110`, `RFC 9112`, `RFC 3875`

[Computerphile web server in 25 lines (in Rust)](https://youtu.be/7GBlCinu9yg) and other Computerphile vids

#### AI usage

AI was used:
- as a research and learning tool
- to summarize RFCs and HTTP rules
- to review code, spot bugs and design tests
- and occasionally, to automate the writing of some parsing logic