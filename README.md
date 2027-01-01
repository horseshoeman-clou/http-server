# minihttp

A small HTTP/1.1 static file server written in C++ directly on POSIX sockets, with no HTTP libraries.

## Features

- Serves static pages from `www/`
- One thread per connection
- Keep-alive (persistent connections)
- `200`, `400` and `404` responses with `Content-Type` and `Content-Length`

## Project layout

```
.
├── server.cpp      # the server
├── www/            # static pages it serves
│   ├── index.html
│   └── about.html
├── benchmark.md    # measurements and test setup
└── README.md
```

## Build and run

```
g++ -Wall -Wextra -O2 -pthread server.cpp -o server
./server
```

Run it from the project folder, because `www/` is a relative path. Then open `http://localhost:8080/`.

| Path | Serves |
|---|---|
| `/` | `www/index.html` |
| `/about` | `www/about.html` |
| anything else | 404 |

## How it works

1. The main thread creates a listening socket and loops on `accept()`.
2. Each accepted connection gets its own detached thread.
3. That thread reads into a buffer until it sees `\r\n\r\n`, which ends the request headers. TCP is a byte stream, so one `read()` may hold part of a request or more than one.
4. It parses the request line, maps the path to a file and writes the response.
5. It repeats on the same connection until the client disconnects or asks to close. It also closes after a bad request, an HTTP/1.0 request or a non-GET method.

Paths are matched against a fixed list, so a request cannot reach files outside it. Headers larger than about 8 KB cause the connection to be dropped, and `SIGPIPE` is ignored so that a disconnecting client cannot kill the server.

## Benchmarks

`wrk -t4 -c100 -d10s --latency http://localhost:8080/`, serving a tiny page, with `wrk` on the same machine.

| Version | Requests/sec | p50 | p99 |
|---|---|---|---|
| New connection per request | 12,426 | 7.73 ms | 10.54 ms |
| Keep-alive | 101,991 | 0.57 ms | 2.68 ms |

Reusing connections avoids a TCP handshake and a new thread for every request.

An earlier run with a listen backlog of 10 had a p99 of 627 ms and 7 timeouts. Raising it to `SOMAXCONN` removed the long tail at about the same throughput. Kernel overflow counters confirmed that the connection queue was filling up. See `benchmark.md` for details.

## Known limitations

- A single `write()` may not send all of a large response.
- No idle timeout, so a silent client holds its thread indefinitely.
- No limit on the number of threads.
- Request bodies are not read.
- `Connection: close` is found by a simple text search, not real header parsing.
- Non-GET requests are answered like GET, then the connection is closed.
- IPv4 only, and it listens on all interfaces. It is a learning project, not meant for public networks.

## Future work

- Compare thread-per-connection with a thread pool and `epoll`
- Idle timeouts and connection limits
- A live admin console
