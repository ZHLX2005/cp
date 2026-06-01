#include "TcpServer.h"
#include "EventLoop.h"
#include "Timer.h"
#include <iostream>
#include <atomic>
#include <signal.h>

std::atomic<int> connectionCount(0);
std::atomic<int> messageCount(0);

void onConnection(const TcpConnectionPtr& conn) {
    ++connectionCount;
    std::cout << "[Server] Connection " << conn->name()
              << (conn->connected() ? " UP" : " DOWN")
              << " (total: " << connectionCount.load() << ")\n";
}

void onMessage(const TcpConnectionPtr& conn, const char* data, ssize_t len) {
    ++messageCount;
    std::string msg(data, len);
    std::cout << "[Server] " << conn->name() << " recv: " << msg.substr(0, std::min(msg.size(), size_t(100)));
    if (msg.size() > 100) std::cout << "...";
    std::cout << " (msg# " << messageCount.load() << ")\n";

    // Echo back
    conn->send(msg);
}

int main() {
    std::cout << "=== Muduo-style High Concurrency Server ===\n";

    signal(SIGPIPE, SIG_IGN);

    EventLoop mainLoop;
    InetAddress listenAddr(9999);
    TcpServer server(&mainLoop, listenAddr, "EchoServer");

    server.setConnectionCallback(onConnection);
    server.setMessageCallback(onMessage);
    server.setNumThreads(4);  // 4 IO threads

    std::cout << "Starting server on port 9999 with 4 IO threads...\n";
    server.start();

    std::cout << "Server started. Press Ctrl+C to stop.\n";

    // Run for a while then report stats
    int64_t startTime = Timestamp::now().microSecondsSinceEpoch();
    mainLoop.runEvery(5.0, []() {
        std::cout << "[Stats] Connections: " << connectionCount.load()
                  << ", Messages: " << messageCount.load() << "\n";
    });

    mainLoop.loop();

    return 0;
}
