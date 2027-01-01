# Benchmarks

Thread-per-connection server serving `www/index.html`. The backlog runs send one request per connection (`Connection: close`); the keep-alive run reuses connections. `wrk` ran on the same machine as the server.

```
wrk -t4 -c100 -d10s --latency http://localhost:8080/
```

## Environment

- Machine: laptop
- CPU: Intel Core i5-1145G7 @ 2.60GHz, 8 logical cores
- RAM: 14 GiB usable
- OS: Ubuntu 26.04.1 LTS, kernel 7.0.0-44-generic
- Compiler: g++ 15.2.0, flags `-O2 -pthread`

## Effect of the listen backlog

| Metric | `listen(fd, 10)` | `listen(fd, SOMAXCONN)` |
|---|---|---|
| Requests/sec | 12,296 | 12,426 |
| p50 latency | 0.77 ms | 7.73 ms |
| p99 latency | 626.78 ms | 10.54 ms |
| Max latency | 1.67 s | 17.76 ms |
| Timeouts | 7 | none reported |

Throughput was about the same. The larger backlog raised the median but removed the long tail.

**Cause:** with a backlog of 10, the pending-connection queue overflows under 100 concurrent clients. In a later check with a newer build, a run with the long tail (p99 901 ms) added 1,353 to `TcpExtListenOverflows`, while a `SOMAXCONN` run (p99 7.9 ms) added none. The slow connections are consistent with dropped connection attempts being retried.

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
## Keep-alive

Same command, with persistent connections.

| Metric | Connection: close | Keep-alive |
|---|---|---|
| Requests/sec | 12,426 | 101,991 |
| p50 latency | 7.73 ms | 0.57 ms |
| p99 latency | 10.54 ms | 2.68 ms |
| Max latency | 17.76 ms | 21.38 ms |

### Raw output

```
  4 threads and 100 connections
  Thread Stats   Avg      Stdev     Max   +/- Stdev
    Latency   653.34us  519.99us  21.38ms   92.74%
    Req/Sec    25.63k     2.48k   34.69k    70.25%
  Latency Distribution
     50%  570.00us
     75%  821.00us
     90%    1.05ms
     99%    2.68ms
  1020229 requests in 10.00s, 75.89MB read
Requests/sec: 101991.36
Transfer/sec:      7.59MB
```