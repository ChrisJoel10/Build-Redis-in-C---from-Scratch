# Build Redis in C++ from Scratch

This is a clone of Redis implemented in C++ from scratch. It supports basic key-value operations, the RESP protocol, and handles concurrent connections using a thread pool.

## Features

- **Networking**: Non-blocking I/O with `poll` (Linux) / `WSAPoll` (Windows).
- **Protocol**: Full RESP (Redis Serialization Protocol) parser.
- **Multi-threading & Concurrency**: Uses a **Thread Pool** to execute commands in parallel across multiple worker threads, ensuring the main event loop remains non-blocking.
- **Thread Safety**: The Key-Value store is protected by `std::shared_mutex`, allowing concurrent reads and exclusive writes.
- **Persistence**: Supports `SAVE` to disk and automatic `LOAD` on startup.
- **TTL & Expiration**: Supports key expiration with `EXPIRE` and `TTL`.
- **Data Types**: Supports **Strings** and **Lists**.
- **Commands**:
  - **Basic**: `PING`, `ECHO`, `INFO`, `SCAN`
  - **Strings**: `SET`, `GET`, `DEL`
  - **Lists**: `LPUSH`, `LPOP`, `LRANGE`
  - **Expiration**: `EXPIRE`, `TTL`
  - **Persistence**: `SAVE`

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

### GUI Client Support

The server supports standard Redis GUI clients like **Another Redis Desktop Manager**.

**Console Interaction:**
![GUI Console](docs/gui_console.png)

**Server Info:**
![GUI Info](docs/gui_info.png)

### Custom CLI Client
![CLI Client](docs/image.png)

### Server Logs
![Server Logs](docs/server_logs.png)

## Benchmarking

A benchmark tool is included, which can be run as follows:

```bash
./benchmark
```

![Benchmark Results](docs/benchmark.png)
