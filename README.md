# CoreServe

An HTTP server written from scratch in C++98, with no external libraries. One process and one `epoll` loop handle every client connection, file transfer, and CGI pipe, driven by an NGINX-style configuration file.

CoreServe is the portfolio name of **WebServ**, a team project from the 1337 (42 Network) curriculum.

## Features

- **Event-driven I/O:** non-blocking client sockets and CGI pipes, multiplexed by a single `epoll` instance.
- **Incremental request parsing:** a state machine consumes data as it arrives, including `Content-Length`, chunked, and `multipart/form-data` bodies.
- **Methods:** `GET`, `POST`, and `DELETE`, with an allow-list per location.
- **File uploads:** request bodies are written to disk as they arrive, then moved to the upload directory.
- **CGI:** runs Python and PHP scripts through `fork` and `execve`. A script that hangs is killed and the client gets a `504`, while other clients keep being served.
- **Virtual hosts:** several `server` blocks can share one address and port, selected by the `Host` header.
- **Static content:** index files, directory listings, redirects, MIME types, and custom error pages.
- **Sessions:** a `SESSID` cookie identifies each visitor and is passed on to CGI scripts.

## How it works

```mermaid
flowchart LR
    Client([Client]) --> Loop[epoll event loop]
    Loop --> Parser[Request parser]
    Parser --> Host[Choose server by Host header]
    Host --> Location[Match location]
    Location --> Static[Static file or listing]
    Location --> Upload[Upload or delete]
    Location --> CGI[CGI process]
    Static --> Response[Response]
    Upload --> Response
    CGI -->|pipes watched by epoll| Response
    Response --> Client
```

1. The loop accepts a connection and feeds whatever bytes are available to that client's parser.
2. Once the headers are complete, the server block is chosen. Its body size limit applies while the body is read.
3. The longest matching `location` decides what is allowed and how the request is handled.
4. For CGI, the script's pipes join the same `epoll` instance, so a slow script does not block the loop.
5. The response is sent in pieces as the socket becomes writable, then the connection is closed.

## Getting started

### Linux

You need `make` and a C++ compiler. The sample CGI scripts also need `python3` and `php-cgi`.

```bash
make
./webserv config_files/webserv.conf
```

Open <http://localhost:8080> for a demo page that exercises uploads, CGI, redirects, and error pages. Stop the server with `Ctrl+C`.

### macOS and Windows

`epoll` only exists on Linux, so use Docker. From the root of the repository:

```bash
docker run --rm -it -p 127.0.0.1:8080:8080 -v "$PWD":/src:ro debian:bookworm-slim bash -c '
  apt-get update && apt-get install -y g++ make python3 php-cgi &&
  cp -r /src /app && cd /app &&
  sed -i "s/host 127.0.0.1/host 0.0.0.0/" config_files/webserv.conf &&
  make re && ./webserv config_files/webserv.conf'
```

The `sed` line makes the server listen on all of the container's interfaces, so that Docker can forward the port. Your copy of the file is not changed.

## Try it

With the server running on `config_files/webserv.conf`:

```bash
echo "hello" > note.txt

# Upload a file, read it back, delete it
curl -i -F "file=@note.txt" http://localhost:8080/      # 201
curl -i http://localhost:8080/uploads/note.txt          # 200
curl -i -X DELETE http://localhost:8080/uploads/note.txt # 204

# Send the same file with chunked encoding
curl -i -H "Transfer-Encoding: chunked" --data-binary @note.txt http://localhost:8080/chunked.txt # 201

# Run CGI scripts
curl -i "http://localhost:8080/cgi-bin/test.py?name=core"
curl -i -d "name=core" http://localhost:8080/cgi-bin/test.php

# Virtual hosts: b.com accepts 1 MB, a.com accepts 100 MB
head -c 2000000 /dev/zero > big.bin
curl -i -H "Host: a.com" -F "file=@big.bin" http://localhost:8080/ # 201
curl -i -H "Host: b.com" -F "file=@big.bin" http://localhost:8080/ # 413
```

## Configuration

```nginx
server {
    listen 8080;
    host 127.0.0.1;
    server_name a.com;
    root ./src/http/www;
    index index.html index.htm;
    client_max_body_size 100M;
    error_page 404 /my_404.html;

    location / {
        allow_methods GET POST DELETE;
        autoindex on;
        upload_store ./src/http/www/uploads;
    }

    location /cgi-bin {
        root ./src/http/www/cgi-bin;
        allow_methods GET POST;
        cgi_pass .py /usr/bin/python3;
        cgi_pass .php /usr/bin/php-cgi;
    }
}
```

**Server directives**

| Directive | Purpose | Default |
| --- | --- | --- |
| `listen` | Port, once per server block | `8000` |
| `host` | IPv4 address to bind | `127.0.0.1` |
| `server_name` | One or more names matched against `Host` | none |
| `root` | Directory to serve | `.` |
| `index` | Files to try for a directory | `index.html` |
| `client_max_body_size` | Largest request body, in bytes or with a `K` or `M` suffix | `1M` |
| `error_page` | One or more codes (400 to 599), then a page under `root` | built-in page |

If no name matches the `Host` header, the first server block for that address and port answers.

**Location directives**

| Directive | Purpose | Default |
| --- | --- | --- |
| `allow_methods` | Any of `GET`, `POST`, `DELETE` | `GET` |
| `root` | Directory for this location; the location prefix is removed from the path | server `root` |
| `index` | Files to try for a directory | server `index` |
| `autoindex` | Directory listing, `on` or `off` | `off` |
| `return` | Redirect: `301`, `302`, `303`, `307`, or `308`, then a URL | none |
| `upload_store` | Existing directory for uploaded files | `uploads` under the server `root` |
| `cgi_pass` | File extension, then its interpreter | none |

An invalid file stops the server at startup with a message naming the problem.

## Project structure

```text
config_files/   Sample configurations
src/config/     Configuration tokenizer, parser, and validation
src/server/     Listening sockets, event loop, client I/O, timeouts, logs
src/http/       Request parser, response builder, MIME types
src/http/www/   Demo site and CGI scripts
src/cgi/        CGI processes and sessions
```

## Scope and limits

CoreServe was built to learn how HTTP servers work. It is not hardened for production, so run it on a local or trusted network.

- It accepts HTTP/1.0 and HTTP/1.1 requests, and answers with HTTP/1.0 and `Connection: close`. There is no keep-alive.
- There is no TLS.
- Upload file names are not sanitized.
- CGI scripts have a 2-second limit, checked on each pass of the loop. On an idle server, the `504` can take about 5 seconds.
- The Makefile builds with AddressSanitizer, which suits development more than benchmarking.

## Team

| Member | Main areas |
| --- | --- |
| `memahamo` ([@eyreem](https://github.com/eyreem)) | Configuration parsing and validation, event loop, client reads and writes, CGI event handling and timeouts, logging, clean shutdown |
| `sjoukni` | HTTP request parsing, request routing, error pages, MIME types |
| `hakader` | CGI execution, sessions, demo site |

Response handling was shared work. This repository is a clean import of the final version; development took place in the team's own repository.

AI tools were used as a learning aid for RFC wording, system call concepts, and syntax. The core implementation was written by the team.

## References

- [RFC 9112: HTTP/1.1](https://datatracker.ietf.org/doc/html/rfc9112)
- [RFC 1945: HTTP/1.0](https://datatracker.ietf.org/doc/html/rfc1945)
- [RFC 3875: The Common Gateway Interface (CGI) 1.1](https://datatracker.ietf.org/doc/html/rfc3875)
- [Beej's Guide to Network Programming](https://beej.us/guide/bgnet/)
- Linux manual pages: `epoll(7)`, `socket(2)`, `fork(2)`, `execve(2)`
