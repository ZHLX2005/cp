#include "TcpServer.h"
#include "EventLoop.h"
#include "InetAddress.h"
#include "Buffer.h"
#include "Logging.h"
#include "Atomic.h"
#include "Thread.h"
#include "ThreadPool.h"
#include "MemoryPool.h"
#include "StateMachine.h"
#include "StringUtil.h"
#include "ConcurrentHashMap.h"
#include "RateLimiter.h"
#include <iostream>
#include <thread>
#include <chrono>
#include <vector>
#include <csignal>
#include <signal.h>

using namespace muduo;

std::atomic<int64_t> g_totalConnections{0};
std::atomic<int64_t> g_totalMessages{0};
std::atomic<int64_t> g_totalBytes{0};

class EchoServer {
public:
    EchoServer(EventLoop* loop, const InetAddress& addr, int threads)
        : server_(loop, addr, "EchoServer", TcpServer::kReusePort) {
        server_.setConnectionCallback([this](const TcpConnectionPtr& conn) {
            onConnection(conn);
        });
        server_.setMessageCallback([this](const TcpConnectionPtr& conn, Buffer* buf, Timestamp) {
            onMessage(conn, buf);
        });
        server_.setNumThreads(threads);
    }

    void start() { server_.start(); }

private:
    void onConnection(const TcpConnectionPtr& conn) {
        ++g_totalConnections;
        LOG_INFO("Connection %s %s (total: %ld)",
                 conn->name().c_str(),
                 conn->connected() ? "UP" : "DOWN",
                 g_totalConnections.load());
    }

    void onMessage(const TcpConnectionPtr& conn, Buffer* buf) {
        int64_t bytes = buf->readableBytes();
        g_totalMessages.fetch_add(1);
        g_totalBytes.fetch_add(bytes);

        while (buf->readableBytes() > 0) {
            std::string msg = buf->retrieveAllAsString();
            LOG_DEBUG("Received: %s", msg.substr(0, 50).c_str());
            conn->send(msg);
        }
    }

    TcpServer server_;
};

void testLogging() {
    std::cout << "\n=== Testing Logging ===\n";
    Logger::instance().setLevel(Logger::DEBUG);
    LOG_INFO("This is an info message");
    LOG_DEBUG("This is a debug message");
    LOG_WARN("This is a warning message");
    LOG_ERROR("This is an error message");
}

void testAtomic() {
    std::cout << "\n=== Testing Atomic Operations ===\n";
    AtomicInt64 counter;

    std::vector<std::thread> threads;
    for (int i = 0; i < 10; ++i) {
        threads.emplace_back([&counter]() {
            for (int j = 0; j < 1000; ++j) {
                counter.incrementAndGet();
            }
        });
    }
    for (auto& t : threads) t.join();

    std::cout << "Atomic counter final value: " << counter.get() << "\n";
    std::cout << "Expected: 10000\n";
}

void testMemoryPool() {
    std::cout << "\n=== Testing Memory Pool ===\n";
    MemoryPool pool(sizeof(int) * 100);

    std::vector<int*> ptrs;
    for (int i = 0; i < 100; ++i) {
        auto* p = static_cast<int*>(pool.allocate());
        *p = i;
        ptrs.push_back(p);
    }

    for (int i = 0; i < 100; ++i) {
        if (*ptrs[i] != i) {
            std::cout << "Error at index " << i << "\n";
        }
        pool.deallocate(ptrs[i]);
    }

    std::cout << "Memory pool: " << pool.totalBlocks()
              << " blocks, " << pool.freeBlocks() << " free\n";
}

void testStringUtil() {
    std::cout << "\n=== Testing String Utility ===\n";
    using namespace string;

    std::string s = "  hello, world!  ";
    std::cout << "trim: '" << trim(s) << "'\n";

    auto parts = split("a,b,c,d", ",");
    std::cout << "split: ";
    for (const auto& p : parts) std::cout << p << " ";
    std::cout << "\n";

    std::cout << "startsWith: " << startsWith("hello world", "hello") << "\n";
    std::cout << "endsWith: " << endsWith("hello world", "world") << "\n";
    std::cout << "replace: " << replace("hello world", "world", "muduo") << "\n";
    std::cout << "isNumeric: " << isNumeric("12345") << "\n";
}

void testStateMachine() {
    std::cout << "\n=== Testing State Machine ===\n";
    TcpConnectionStateMachine sm;

    std::cout << "Initial: " << sm.currentState() << "\n";

    sm.setState("LISTEN");
    sm.execute();

    sm.setReceivedSyn();
    sm.setState("SYN_RECEIVED");
    sm.execute();

    sm.setReceivedAck();
    sm.setState("ESTABLISHED");
    sm.execute();

    std::cout << "Possible transitions: ";
    for (const auto& t : sm.getPossibleTransitions()) {
        std::cout << t << " ";
    }
    std::cout << "\n";
}

void testConcurrentHashMap() {
    std::cout << "\n=== Testing Concurrent HashMap ===\n";
    ConcurrentHashMap<std::string, int> map(16, 4);

    map.put("key1", 100);
    map.put("key2", 200);
    map.put("key3", 300);

    int value;
    if (map.get("key1", &value)) {
        std::cout << "key1 = " << value << "\n";
    }

    map.remove("key2");
    std::cout << "size after remove: " << map.size() << "\n";
}

void testRateLimiter() {
    std::cout << "\n=== Testing Rate Limiter ===\n";
    RateLimiter limiter(100, 100);

    int allowed = 0;
    for (int i = 0; i < 150; ++i) {
        if (limiter.tryAcquire()) {
            ++allowed;
        }
    }
    std::cout << "Token bucket - Allowed: " << allowed << "/150 (rate=100, capacity=100)\n";

    SlidingWindowRateLimiter swLimiter(10, 1000);
    allowed = 0;
    for (int i = 0; i < 20; ++i) {
        if (swLimiter.tryAcquire()) {
            ++allowed;
        }
    }
    std::cout << "Sliding window - Allowed: " << allowed << "/20 (max=10, window=1000ms)\n";
}

void testThreadPool() {
    std::cout << "\n=== Testing Thread Pool ===\n";
    EventLoop loop;
    ThreadPool pool(&loop, "TestPool");
    pool.setNumThreads(4);

    AtomicInt64 counter;
    counter.set(0);
    CountDownLatch latch(4);

    pool.start([&latch](EventLoop*) { latch.countDown(); });
    latch.wait();

    for (int i = 0; i < 4; ++i) {
        loop.runInLoop([&counter, &latch, i]() {
            for (int j = 0; j < 100; ++j) {
                counter.fetchAdd(1);
            }
            if (i == 3) latch.countDown();
        });
    }

    std::this_thread::sleep_for(std::chrono::milliseconds(100));
    std::cout << "Thread pool counter: " << counter.get() << "\n";
}

int main() {
    std::cout << "========================================\n";
    std::cout << "  Muduo Pro - Production Grade Library\n";
    std::cout << "========================================\n";
    std::cout << "PID: " << getpid() << "\n";
    std::cout << "Date: " << Timestamp::now().toFormattedString() << "\n\n";

    testLogging();
    testAtomic();
    testMemoryPool();
    testStringUtil();
    testStateMachine();
    testConcurrentHashMap();
    testRateLimiter();
    testThreadPool();

    std::cout << "\n========================================\n";
    std::cout << "  Starting Echo Server on port 9999\n";
    std::cout << "========================================\n\n";

    signal(SIGPIPE, SIG_IGN);
    Logger::instance().setLevel(Logger::INFO);

    EventLoop mainLoop;
    InetAddress listenAddr(9999);
    EchoServer server(&mainLoop, listenAddr, 4);
    server.start();

    mainLoop.runEvery(5.0, []() {
        std::cout << "--- Stats ---\n";
        std::cout << "  Connections: " << g_totalConnections.load() << "\n";
        std::cout << "  Messages:   " << g_totalMessages.load() << "\n";
        std::cout << "  Bytes:      " << g_totalBytes.load() << "\n";
    });

    mainLoop.loop();
    return 0;
}
