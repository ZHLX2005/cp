#include "TcpServer.h"
#include "Acceptor.h"
#include "EventLoop.h"
#include "ThreadPool.h"
#include <iostream>

TcpServer::TcpServer(EventLoop* loop, const InetAddress& listenAddr,
                     const std::string& name)
    : loop_(loop), name_(name),
      acceptor_(new Acceptor(loop, listenAddr)),
      numThreads_(0) {
    acceptor_->setNewConnectionCallback(
        [this](int fd, const InetAddress& peer) { newConnection(fd, peer); });
}

TcpServer::~TcpServer() {
    loop_->assertInLoopThread();
    for (auto& pair : connections_) {
        TcpConnectionPtr conn = pair.second;
        pair.second.reset();
        conn->getLoop()->runInLoop([conn]() { conn->connectDestroyed(); });
    }
}

void TcpServer::setNumThreads(int numThreads) {
    numThreads_ = numThreads;
    threadPool_ = std::make_unique<ThreadPool>(loop_, numThreads_);
    if (threadPoolInitCallback_) {
        threadPool_->setInitCallback(threadPoolInitCallback_);
    }
}

void TcpServer::start() {
    if (numThreads_ > 0 && threadPool_) {
        threadPool_->start();
    }
    acceptor_->listen();
}

void TcpServer::newConnection(int sockFd, const InetAddress& peerAddr) {
    loop_->assertInLoopThread();
    EventLoop* ioLoop = loop_;
    if (numThreads_ > 0 && threadPool_) {
        ioLoop = threadPool_->getNextLoop();
    }

    char buf[32];
    snprintf(buf, sizeof(buf), "-%s#%d", name_.c_str(), static_cast<int>(connections_.size()));
    std::string connName = name_ + buf;

    TcpConnectionPtr conn = std::make_shared<TcpConnection>(ioLoop, connName,
                                                            sockFd, InetAddress(0), peerAddr);
    connections_[connName] = conn;

    conn->setMessageCallback(messageCallback_);
    conn->setConnectionCallback(connectionCallback_);
    conn->setCloseCallback([this](const TcpConnectionPtr& c) { removeConnection(c); });

    ioLoop->runInLoop([conn]() { conn->connectEstablished(); });
}

void TcpServer::removeConnection(const TcpConnectionPtr& conn) {
    loop_->runInLoop([this, conn]() {
        connections_.erase(conn->name());
    });
}
