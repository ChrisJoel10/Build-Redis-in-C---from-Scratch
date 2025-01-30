# Build Redis in C++ from Scratch

This is a clone of Redis implemented in C++ from scratch. It supports basic key-value operations, the RESP protocol, and handles concurrent connections using a thread pool.

## Features

- **Networking**: Non-blocking I/O with `poll` (Linux) / `WSAPoll` (Windows).
- **Protocol**: Full RESP (Redis Serialization Protocol) parser.
- **Multi-threading & Concurrency**: Uses a **Thread Pool** to execute commands in parallel across multiple worker threads, ensuring the main event loop remains non-blocking.
- **Thread Safety**: The Key-Value store is protected by `std::shared_mutex`, allowing concurrent reads and exclusive writes.
- **Commands**:
  - `PING`: Returns PONG.
  - `ECHO <msg>`: Echoes the message.
  - `SET <key> <value>`: Stores a key-value pair.
  - `GET <key>`: Retrieves a value by key.
  - `DEL <key> ...`: Deletes one or more keys.

## Prerequisites

-   **C++ Compiler**: GCC (MinGW) or MSVC.
-   **Build System**: CMake.

## Building

```bash
mkdir build
cd build
cmake -G "MinGW Makefiles" ..
cmake --build .
```

## Running

Start the server:

```bash
./redis-server
```

### Connecting

You can connect to the server using either the official Redis client or the included custom client.

**Option 1: Using the included custom client**

```bash
./redis-client
```

**Option 2: Using the official redis-cli**

```bash
redis-cli -p 6379
```

## Benchmarking

A benchmark tool is included, which can be run as follows:

```bash
./benchmark
```
