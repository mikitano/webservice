*This project was created as part of the 42 curriculum by [brendos-](https://github.com/BrenoLSR), [mkitano](https://github.com/mikitano), and [namatias](https://github.com/NataliaMatias2024).*

# webserv

An HTTP/1.1 server written from scratch in **C++98**, non-blocking and event-driven, inspired by NGINX.

## Description

**webserv** is a 42 project whose goal is to understand how HTTP works in practice: opening sockets, accepting multiple connections simultaneously, parsing requests, building responses with the correct status codes, and executing external programs through CGI. The server can be tested using a real browser, `curl`, `telnet`, or custom scripts.

### Overview

The program receives a configuration file (using the NGINX-style `server { ... }` syntax) and starts one or more listeners based on its contents. All I/O (listening sockets, clients, and CGI pipes) goes through **a single `poll()`**, which monitors reading and writing simultaneously. No `read`/`recv`/`write`/`send` calls are made outside `poll()`, and `errno` is never checked after these operations.

### Features

- **GET**, **POST**, and **DELETE** methods (and **HEAD** for file responses)
- Serving static websites, with a default `index` file and configurable **autoindex** (directory listing) per route
- **File uploads** (`multipart/form-data`) to a directory configured per route
- **CGI** by file extension (e.g., `.py`, `.php`, `.bla`), with `chdir` to the script directory, CGI environment variables, and support for request bodies and EOF as the end-of-data indicator
- Requests with **`Transfer-Encoding: chunked`** (the body is decoded before being passed to CGI)
- HTTP **redirections** (`return`)
- **Multiple ports / interfaces** (`listen`) serving different content
- Configurable **error pages** by status code, with default pages when none are configured
- **Request body size limit** (`client_max_body_size`) at the server and location levels
- Client and CGI **timeouts**, preventing requests from hanging indefinitely
- Graceful shutdown with `SIGINT`/`SIGTERM`; `SIGPIPE` is ignored to prevent the server from crashing when a client disconnects

### Architecture

The code is organized into modules:

| Module | Responsibility |
|---|---|
| `config/` | **Lexer** (tokens), **Parser** (directives), `ConfigReader`, and the `Config` / `ServerConfig` / `LocationConfig` models |
| `network/` | **Server** (main loop), `SocketServer` (listening sockets), `LoopingEvent` (`poll()`), `Client` / `ClientInfo`, `Signal` |
| `http/` | `HttpRequest` (incremental parser), `HttpResponse`, `RequestHandler` (routes, methods, autoindex, upload, delete), `HttpSession` (one per client), `FileJob`, `MultipartParser`, `MimeTypes` |
| `cgi/` | `CgiHandler` (fork/exec/pipes/timeout), `CgiEnv`, `CgiAdapter`, `CgiOutputParser`, `PathResolver` |
| `utils/` | `Logger`, `Utils` |

Request flow:

1. `Server` accepts the client on the listener and creates a `Client` + an `HttpSession`.
2. When `poll()` signals that data is available for reading, the received bytes are passed to the `HttpSession`.
3. `HttpSession` parses the request, selects the server/location, and uses `RequestHandler` (static file, upload, delete, redirect, or CGI).
4. If it is a CGI request, the session exposes the pipe file descriptors, which `Server` registers in the same `poll()`.
5. The response bytes are returned to the `Client` and sent when `poll()` signals that writing is possible.

## Instructions

### Requirements

- Linux (or macOS)
- A `c++` compiler with C++98 support
- To test CGI: the corresponding interpreter (e.g., `python3`, `php-cgi`)

### Compilation

```bash
make        # compiles (-Wall -Wextra -Werror -std=c++98)
make clean  # removes object files
make fclean # removes object files and the executable
make re     # recompiles everything
```

### Execution

```bash
./webserv <configuration_file>
```

Example:

```bash
./webserv conf/default.conf
```

If the program is not given exactly one argument, it displays `Usage: ./webserv <config_file>` and exits. To see debug messages, change `Logger::SERVER` to `Logger::DEBUG` in the `Logger::setLevel` call in `main.cpp`.

### Configuration File

Commented example:

```nginx
server {
    listen 8080;                      # port, or ip:port (e.g., 127.0.0.1:8080)
    server_name localhost;
    client_max_body_size 1M;          # accepts K and M suffixes
    error_page 404 /errors/404.html;  # error page by status code

    location / {
        root ./www;
        index index.html;
        allow_methods GET POST DELETE;
        autoindex off;
    }

    location /uploads {
        root ./www/uploads;
        allow_methods GET POST DELETE;
        upload_store ./www/uploads;
        client_max_body_size 10M;     # location-specific limit
        autoindex on;
    }

    location /cgi-bin {
        root ./www/cgi-bin;
        allow_methods GET POST;
        cgi .py /usr/bin/python3;     # extension + interpreter
    }

    location /old {
        return 301 /new;              # redirection
    }
}
```

### Testing

```bash
# GET
curl -i http://localhost:8080/

# Upload
curl -i -F "file=@foto.png" http://localhost:8080/uploads

# DELETE
curl -i -X DELETE http://localhost:8080/uploads/foto.png

# Chunked body
curl -i -H "Transfer-Encoding: chunked" -d "content" http://localhost:8080/cgi-bin/script.py

# Manual request
telnet localhost 8080
```

It is also worth testing with a browser, comparing headers with NGINX, running the tester provided by 42 (`cgi_tester`), and writing stress-test scripts (Python/Go) to check that the server remains running with many clients, disconnections during requests, and malformed requests.

## Technical Choices

- **A single `poll()`** for listeners, clients, and CGI pipes, with simultaneous read and write monitoring.
- **Incremental HTTP parser**: requests may arrive in chunks; there are limits for the request line, headers, number of headers, and chunks, returning appropriate 4xx responses (414, 431, 413, etc.).
- **One `HttpSession` per client**, separating the network layer (`Server`/`Client`) from the HTTP layer.
- **`fork` only for CGI**, with an inactivity timeout and a maximum total execution time.
- **Tolerant and validated configuration**: duplicate directives, invalid methods, ports outside the 1–65535 range, and invalid sizes produce clear startup errors.

## Resources

### References

- [The Proactor and Reactor Design Patterns](https://www.youtube.com/watch?v=Vm5l8zH4hOE)
- [Visual Nuts and Bolts of a HTTP Webserver](https://medium.com/@md.abir1203/nuts-and-bolts-of-a-http-webserver-94549992f660)
- [Webserv: A C++ Webserver](https://hackmd.io/@laian/SJZHcOsmT)
- [RFC 9110 – HTTP Semantics](https://www.rfc-editor.org/rfc/rfc9110)
- [RFC 9112 – HTTP/1.1](https://www.rfc-editor.org/rfc/rfc9112)
- [RFC 3875 – The Common Gateway Interface (CGI) Version 1.1](https://www.rfc-editor.org/rfc/rfc3875)
- [RFC 7578 – multipart/form-data](https://www.rfc-editor.org/rfc/rfc7578)
- [NGINX Documentation – `Server names`](https://nginx.org/en/docs/http/server_names.html)
- [NGINX Documentation – `ngx_http_core_module`](https://nginx.org/en/docs/http/ngx_http_core_module.html)
- [Beej's Guide to Network Programming](https://beej.us/guide/bgnet/)
- Manual pages: `man`

### Use of AI

AI was used as a study and review aid, never as a substitute for understanding:

- **Conceptual learning:** explanations of non-blocking sockets, `poll()`, connection lifecycle, and integrating CGI pipes into the event loop.
- **Planning:** task distribution within the group, checklists of small steps for the connection loop, and a list of adjustments for integrating `HttpSession` with `Server`/`Client`.
- **Code review:** discussions of code snippets and edge cases (timeouts, disconnections, body size limits).
- **Documentation:** initial draft of this README.

All code included in the project was reviewed, tested, and understood by the group members.

## Authors

- `namatias`: networking (sockets, `poll()`, `Server`, `Client`, signals, timeouts) and preparation for integration with `HttpSession`
- `brendos-`: HTTP parser, CGI, `HttpSession`, and integration of networking with CGI
- `mkitano`: configuration file parser (`Lexer`, `Parser`, `Config`) and configuration data models (`Config`, `ServerConfig`, `LocationConfig`)