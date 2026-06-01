# C++ High-Performance Network Library

A production-grade C++ network library inspired by muduo, featuring event-driven architecture with epoll for high-concurrency server development.

## Projects

### muduo_v2 - Production Grade
The main production-ready library with complete features:

**Core Components:**
- EventLoop - Event loop with epoll and timerfd
- EPoller - epoll wrapper
- Channel - File descriptor event handling
- TcpServer/TcpConnection - TCP connection management
- Acceptor - Connection acceptance with SO_REUSEPORT
- Buffer - Ring buffer with scatter-gather I/O
- ThreadPool - Multi-threaded I/O processing
- TimerQueue - High-precision timer using timerfd

**Advanced Components:**
- Logging - Multi-level logging with timestamps
- Atomic - Template atomic operations
- MemoryPool - Memory pool for减少allocation
- Thread - RAII thread management
- StateMachine - TCP state machine implementation
- ConnectionPool - Database/resource connection pooling
- ConcurrentHashMap - Sharded concurrent hash map
- RateLimiter - Token bucket & sliding window algorithms
- TcpClient - Client with auto-reconnect
- StringUtil - String manipulation utilities
- TimerWheel - Hierarchical timer wheel

### muduo - Basic Version
Simplified version for learning purposes.

## Build

```bash
# Build muduo_v2 (recommended)
cd libraries/muduo_v2
g++ -std=c++20 -O2 -Wall -pthread \
    EventLoop.cpp Channel.cpp EPoller.cpp Acceptor.cpp Socket.cpp \
    TcpConnection.cpp TcpServer.cpp ThreadPool.cpp TimerQueue.cpp \
    Timer.cpp Timestamp.cpp InetAddress.cpp Buffer.cpp main.cpp \
    Thread.cpp Logging.cpp Connector.cpp -o echo_server

# Or use cmake (if available)
cd libraries/muduo_v2
mkdir build && cd build
cmake ..
make
```

## Features

- Event-driven, non-blocking I/O with epoll
- Multi-threaded connection handling
- Ring buffer with scatter-gather I/O
- High-precision timers
- Thread pool for parallel I/O
- Production-grade logging
- Atomic operations
- Memory pooling
- Connection pooling
- Rate limiting
- TCP state machine

## Quick Start

```bash
./echo_server
# Server listens on port 9999
# Echoes received messages back to client

# Test
echo "Hello" | nc localhost 9999
```

## Architecture

```
┌─────────────────────────────────────────────┐
│                  TcpServer                   │
├─────────────────────────────────────────────┤
│  Acceptor  │  ThreadPool  │  TimerQueue  │
├────────────┼───────────────┼───────────────┤
│  EventLoop │  EPoller     │    Buffer      │
├────────────┴───────────────┴───────────────┤
│              Channel / Socket               │
├─────────────────────────────────────────────┤
│                   epoll                     │
└─────────────────────────────────────────────┘
```

## Resume Highlights

1. **Event-driven I/O**: epoll-based multiplexing with边缘触发
2. **Multi-threading**: Thread pool for parallel connection handling
3. **Memory Management**: Custom memory pool,减少allocation overhead
4. **Concurrency Control**: Sharded hash map, rate limiter, connection pool
5. **State Machine**: TCP connection state machine implementation
6. **Production Features**: Logging, atomic operations, timer wheel
7. **Modern C++**: C++20, RAII, smart pointers, coroutine-friendly
8. **High Performance**: Zero-copy buffer, lock-free structures
