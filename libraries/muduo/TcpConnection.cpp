#include "TcpConnection.h"
#include "EventLoop.h"
#include <iostream>
#include <unistd.h>
#include <errno.h>

TcpConnection::TcpConnection(EventLoop* loop, const std::string& name,
                               int sockFd, const InetAddress& localAddr,
                               const InetAddress& peerAddr)
    : loop_(loop), name_(name), state_(kConnecting),
      sockFd_(sockFd), channel_(new Channel(loop, sockFd)),
      localAddr_(localAddr), peerAddr_(peerAddr) {
    channel_->setReadCallback([this]() { handleRead(Timestamp::now()); });
    channel_->setWriteCallback([this]() { handleWrite(); });
    channel_->setCloseCallback([this]() { handleClose(); });
    channel_->setErrorCallback([this]() { handleError(); });
}

TcpConnection::~TcpConnection() {
    delete channel_;
    close(sockFd_);
}

void TcpConnection::connectEstablished() {
    loop_->assertInLoopThread();
    if (state_ != kConnecting) return;
    state_ = kConnected;
    channel_->enableReading();
    if (connectionCallback_) {
        connectionCallback_(shared_from_this());
    }
}

void TcpConnection::connectDestroyed() {
    loop_->assertInLoopThread();
    if (state_ == kConnected) {
        state_ = kDisconnected;
        channel_->disableAll();
        if (connectionCallback_) {
            connectionCallback_(shared_from_this());
        }
    }
    channel_->remove();
}

void TcpConnection::handleRead(Timestamp receiveTime) {
    int savedErrno = 0;
    ssize_t n = 0;
    char buf[65536];
    n = read(sockFd_, buf, sizeof(buf));
    if (n > 0) {
        if (messageCallback_) {
            messageCallback_(shared_from_this(), buf, n);
        }
    } else if (n == 0) {
        handleClose();
    } else {
        handleError();
    }
}

void TcpConnection::handleWrite() {
    if (channel_->isWriting()) {
        ssize_t n = write(sockFd_, nullptr, 0);
        if (n > 0) {
            if (writeCompleteCallback_) {
                writeCompleteCallback_(shared_from_this());
            }
        }
    }
}

void TcpConnection::handleClose() {
    loop_->assertInLoopThread();
    if (state_ != kDisconnected) {
        state_ = kDisconnected;
        channel_->disableAll();
        if (closeCallback_) {
            closeCallback_(shared_from_this());
        }
    }
}

void TcpConnection::handleError() {
    handleClose();
}

void TcpConnection::send(const std::string& message) {
    if (state_ == kConnected) {
        if (loop_->isInLoopThread()) {
            sendInLoop(message);
        } else {
            loop_->runInLoop([this, &message]() { sendInLoop(message); });
        }
    }
}

void TcpConnection::sendInLoop(const std::string& message) {
    ssize_t n = write(sockFd_, message.data(), message.size());
    if (n < static_cast<ssize_t>(message.size())) {
        // partial write
    }
}

void TcpConnection::shutdown() {
    if (state_ == kConnected) {
        state_ = kDisconnecting;
        loop_->runInLoop([this]() { shutdownInLoop(); });
    }
}

void TcpConnection::shutdownInLoop() {
    if (!channel_->isWriting()) {
        ::shutdown(sockFd_, SHUT_WR);
    }
}
