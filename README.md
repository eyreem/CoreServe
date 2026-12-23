*This project has been created as part of the 1337 curriculum by memahamo, sjoukni and hakader.*

## Description
Webserv is a fully-functional HTTP web server implemented in C++98. The goal of this project is to understand the inner workings of the HTTP protocol, non-blocking I/O operations (using `epoll` or `poll`), socket programming, and how to serve both static content and dynamic content via CGI. It mimics the core behavior of standard servers like NGINX and is driven by a configuration file.

## Instructions
### Compilation
The project includes a Makefile for easy compilation.
Run the following command at the root of the repository to compile the server:
```bash
make
```

### Execution
After compilation, start the server by providing a configuration file:
```bash
./webserv [path/to/config.conf]
```
If no configuration file is provided, a default one will be used.

### Usage Example
```bash
./webserv config_files/webserv.conf
```
You can then access the server via your browser at `http://localhost:<port>` (depending on the port specified in your configuration file).

## Features & Technical Choices
- **Non-blocking I/O:** Utilizes multiplexing (`epoll` or `select`/`poll`) to handle multiple client connections simultaneously on a single thread without blocking.
- **HTTP Protocol:** Supports methods `GET`, `POST`, and `DELETE`.
- **CGI Support:** Can execute scripts (like PHP or Python) by leveraging `fork` and `execve`, with full environment variable construction and pipe management for stdin/stdout.
- **Configuration Parsing:** Custom parsing engine to setup host, port, server names, default error pages, root directories, and specialized location block rules.
- **File Upload & Auto-Indexing:** Enables file uploading to designated directories and directory listing if autoindex is enabled.

## Resources
- [RFC 2616 - Hypertext Transfer Protocol -- HTTP/1.0](https://datatracker.ietf.org/doc/html/rfc1945)
- [RFC 3875 - The Common Gateway Interface (CGI) Version 1.0](https://datatracker.ietf.org/doc/html/rfc3875)
- [Beej's Guide to Network Programming](https://beej.us/guide/bgnet/)
- Linux manual pages for `epoll(7)`, `socket(2)`, `fork(2)`, `execve(2)`.

### AI Usage
During this project, the core implementation, architectural design, and primary problem-solving loops were entirely handwritten. AI tools (like Copilot/ChatGPT) were utilized strictly as a supplementary learning aid when genuinely stuck, specifically for:
- Clarifying complex terminology from the HTTP and CGI RFCs when manual reading left ambiguities.
- Understanding the theoretical difference between specific system calls (e.g., edge-triggered vs level-triggered in `epoll`).
- Providing simple syntax refreshers.