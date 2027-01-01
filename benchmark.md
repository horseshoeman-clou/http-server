# Benchmarks

Thread-per-connection server, one request per connection (`Connection: close`), serving `www/index.html`. `wrk` ran on the same machine as the server.

```
wrk -t4 -c100 -d10s --latency http://localhost:8080/
```

## Effect of the listen backlog

| Metric | `listen(fd, 10)` | `listen(fd, SOMAXCONN)` |
|---|---|---|
| Requests/sec | 12,296 | 12,426 |
| p50 latency | 0.77 ms | 7.73 ms |
| p99 latency | 626.78 ms | 10.54 ms |
| Max latency | 1.67 s | 17.76 ms |
| Timeouts | 7 | none reported |

Throughput was about the same. The larger backlog raised the median but removed the long tail.

**Likely explanation (not yet verified):** with a backlog of 10 the pending-connection queue overflows under 100 concurrent clients. Connections that get in are served quickly, while dropped ones wait for a TCP retry.

## Raw output

### `listen(fd, 10)`

```
  4 threads and 100 connections
  Thread Stats   Avg      Stdev     Max   +/- Stdev
    Latency    19.55ms  119.59ms   1.67s    96.61%
    Req/Sec     3.10k     1.40k    7.45k    65.66%
  Latency Distribution
     50%  773.00us
     75%    0.93ms
     90%    1.17ms
     99%  626.78ms
  123019 requests in 10.01s, 11.38MB read
  Socket errors: connect 0, read 0, write 0, timeout 7
Requests/sec:  12295.54
Transfer/sec:      1.14MB
```

### `listen(fd, SOMAXCONN)`

```
  4 threads and 100 connections
  Thread Stats   Avg      Stdev     Max   +/- Stdev
    Latency     7.84ms  755.00us  17.76ms   77.66%
    Req/Sec     3.12k   129.39     3.29k    90.75%
  Latency Distribution
     50%    7.73ms
     75%    8.20ms
     90%    8.70ms
     99%   10.54ms
  124361 requests in 10.01s, 11.50MB read
Requests/sec:  12426.07
Transfer/sec:      1.15MB
```
