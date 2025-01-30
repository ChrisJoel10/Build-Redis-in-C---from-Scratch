# Build Redis in C++ from Scratch

This is a clone of Redis implemented in C++ from scratch. It supports basic key-value operations, the RESP protocol, and handles concurrent connections using a thread pool.

## Features

- **Networking**: Non-blocking I/O with `poll` (Linux) / `WSAPoll` (Windows).
- **Protocol**: Full RESP (Redis Serialization Protocol) parser.
- **Concurrency**: Thread pool for command execution and thread-safe KV store.
- **Commands**:
  - `PING`: Returns PONG.
  - `ECHO <msg>`: Echoes the message.
  - `SET <key> <value>`: Stores a key-value pair.
  - `GET <key>`: Retrieves a value by key.
  - `DEL <key> ...`: Deletes one or more keys.

## Building

```bash
mkdir build
cd build
cmake ..
cmake --build .
```

## Running

```bash
./redis-server
```

You can connect using the official `redis-cli`:

```bash
redis-cli -p 6379
```

## Benchmarking

A benchmark tool is included, which can be run as follows:

```bash
./benchmark
```
