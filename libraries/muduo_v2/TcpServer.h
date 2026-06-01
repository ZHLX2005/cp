#pragma once

#include "noncopyable.h"
#include "InetAddress.h"
#include "TcpConnection.h"
#include <map>
#include <memory>
#include <string>
#include <atomic>

class EventLoop;
class Acceptor;
class ThreadPool;

class TcpServer : noncopyable {
public:
    enum Option { kNoReusePort, kReusePort };
    using ThreadPoolInitCallback = std::function<void(EventLoop*)>;

    TcpServer(EventLoop* loop,
               const InetAddress& listenAddr,
               const std::string& name,
               Option option = kNoReusePort);
    ~TcpServer();

    const std::string& name() const { return name_; }
    const std::string& ipPort() const { return ipPort_; }

    void setThreadPoolInitCallback(const ThreadPoolInitCallback& cb) {
        threadPoolInitCallback_ = cb;
    }
    void setConnectionCallback(const TcpConnection::ConnectionCallback& cb) {
        connectionCallback_ = cb;
    }
    void setMessageCallback(const TcpConnection::MessageCallback& cb) {
        messageCallback_ = cb;
    }
    void setWriteCompleteCallback(const TcpConnection::WriteCompleteCallback& cb) {
        writeCompleteCallback_ = cb;
    }
    void setHighWaterMarkCallback(const TcpConnection::HighWaterMarkCallback& cb, size_t mark) {
        highWaterMarkCallback_ = cb;
        highWaterMark_ = mark;
    }

    void setNumThreads(int numThreads);
    size_t connectionCount() const { return connectionCount_; }

    void start();

private:
    void newConnection(int sockFd, const InetAddress& peerAddr);
    void removeConnection(const TcpConnectionPtr& conn);
    void removeConnectionInLoop(const TcpConnectionPtr& conn);

    using ConnectionMap = std::map<std::string, TcpConnectionPtr>;

    EventLoop* loop_;
    const std::string name_;
    const std::string ipPort_;
    std::unique_ptr<Acceptor> acceptor_;
    std::unique_ptr<ThreadPool> threadPool_;
    TcpConnection::ConnectionCallback connectionCallback_;
    TcpConnection::MessageCallback messageCallback_;
    TcpConnection::WriteCompleteCallback writeCompleteCallback_;
    TcpConnection::HighWaterMarkCallback highWaterMarkCallback_;
    size_t highWaterMark_ = 64 * 1024 * 1024;
    ThreadPoolInitCallback threadPoolInitCallback_;
    std::atomic<bool> started_;
    int nextConnId_ = 1;
    ConnectionMap connections_;
    std::atomic<size_t> connectionCount_;
};
