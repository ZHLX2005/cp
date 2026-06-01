#include "TcpServer.h"
#include "Acceptor.h"
#include "EventLoop.h"
#include "ThreadPool.h"
#include "TcpConnection.h"
#include <cstdio>

TcpServer::TcpServer(EventLoop* loop,
                       const InetAddress& listenAddr,
                       const std::string& name,
                       Option option)
    : loop_(loop),
      name_(name),
      ipPort_(listenAddr.toIpPort()),
      acceptor_(new Acceptor(loop, listenAddr, option == kReusePort)),
      threadPool_(new ThreadPool(loop, name_)),
      started_(false),
      connectionCount_(0) {
    acceptor_->setNewConnectionCallback(
        [this](int fd, const InetAddress& peer) { newConnection(fd, peer); });

    threadPool_->setThreadInitCallback(
        [this](EventLoop* loop) { if (threadPoolInitCallback_) threadPoolInitCallback_(loop); });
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
    threadPool_->setNumThreads(numThreads);
}

void TcpServer::start() {
    if (started_.exchange(true) == false) {
        threadPool_->start(threadPoolInitCallback_);
        loop_->runInLoop([this]() { acceptor_->listen(); });
    }
}

void TcpServer::newConnection(int sockFd, const InetAddress& peerAddr) {
    loop_->assertInLoopThread();
    EventLoop* ioLoop = threadPool_->getNextLoop();
    char buf[name_.size() + 32];
    snprintf(buf, sizeof(buf), "-%s#%d", name_.c_str(), nextConnId_);
    ++nextConnId_;
    std::string connName = name_ + buf;

    TcpConnectionPtr conn = std::make_shared<TcpConnection>(ioLoop, connName, sockFd,
                                                           InetAddress(0), peerAddr);
    connections_[connName] = conn;

    conn->setConnectionCallback(connectionCallback_);
    conn->setMessageCallback(messageCallback_);
    conn->setWriteCompleteCallback(writeCompleteCallback_);
    conn->setHighWaterMarkCallback(highWaterMarkCallback_, highWaterMark_);

    conn->setCloseCallback([this](const TcpConnectionPtr& c) { removeConnection(c); });

    ioLoop->runInLoop([conn]() { conn->connectEstablished(); });
    ++connectionCount_;
}

void TcpServer::removeConnection(const TcpConnectionPtr& conn) {
    loop_->runInLoop([this, conn]() { removeConnectionInLoop(conn); });
}

void TcpServer::removeConnectionInLoop(const TcpConnectionPtr& conn) {
    loop_->assertInLoopThread();
    size_t n = connections_.erase(conn->name());
    (void)n;
    EventLoop* ioLoop = conn->getLoop();
    ioLoop->queueInLoop([conn]() { conn->connectDestroyed(); });
    --connectionCount_;
}
