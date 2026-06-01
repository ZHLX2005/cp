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
    using ThreadPoolInitCallback = std::function<void(int)>;

    TcpServer(EventLoop* loop, const InetAddress& listenAddr, const std::string& name);
    ~TcpServer();

    const std::string& name() const { return name_; }

    void setMessageCallback(const TcpConnection::MessageCallback& cb) {
        messageCallback_ = cb;
    }
    void setConnectionCallback(const TcpConnection::ConnectionCallback& cb) {
        connectionCallback_ = cb;
    }
    void setThreadPoolInitCallback(const ThreadPoolInitCallback& cb) {
        threadPoolInitCallback_ = cb;
    }

    void setNumThreads(int numThreads);

    void start();

private:
    void newConnection(int sockFd, const InetAddress& peerAddr);
    void removeConnection(const TcpConnectionPtr& conn);

    EventLoop* loop_;
    std::string name_;
    std::unique_ptr<Acceptor> acceptor_;
    std::map<std::string, TcpConnectionPtr> connections_;
    std::atomic<int> numThreads_;
    std::unique_ptr<ThreadPool> threadPool_;

    TcpConnection::MessageCallback messageCallback_;
    TcpConnection::ConnectionCallback connectionCallback_;
    ThreadPoolInitCallback threadPoolInitCallback_;
};
