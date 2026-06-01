#include "TcpConnection.h"
#include "EventLoop.h"
#include "Socket.h"
#include <errno.h>
#include <iostream>

TcpConnection::TcpConnection(EventLoop* loop,
                               const std::string& name,
                               int sockFd,
                               const InetAddress& localAddr,
                               const InetAddress& peerAddr)
    : loop_(loop),
      name_(name),
      state_(kDisconnected),
      sockFd_(sockFd),
      socket_(new Socket(sockFd)),
      channel_(new Channel(loop, sockFd)),
      localAddr_(localAddr),
      peerAddr_(peerAddr) {
    channel_->setReadCallback([this](Timestamp ts) { handleRead(ts); });
    channel_->setWriteCallback([this]() { handleWrite(); });
    channel_->setCloseCallback([this]() { handleClose(); });
    channel_->setErrorCallback([this]() { handleError(); });

    socket_->setKeepAlive(true);
}

TcpConnection::~TcpConnection() {
    if (state_ != kDisconnected) {
        forceCloseInLoop();
    }
}

void TcpConnection::connectEstablished() {
    loop_->assertInLoopThread();
    if (state_ != kConnecting) {
        return;
    }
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
    loop_->assertInLoopThread();
    int savedErrno = 0;
    ssize_t n = inputBuffer_.readFd(sockFd_, &savedErrno);
    if (n > 0) {
        if (messageCallback_) {
            messageCallback_(shared_from_this(), &inputBuffer_, receiveTime);
        }
    } else if (n == 0) {
        handleClose();
    } else {
        errno = savedErrno;
        handleError();
    }
}

void TcpConnection::handleWrite() {
    loop_->assertInLoopThread();
    if (channel_->isWriting()) {
        ssize_t n = outputBuffer_.writeFd(sockFd_, &errno);
        if (n > 0) {
            outputBuffer_.retrieve(n);
            if (outputBuffer_.readableBytes() == 0) {
                channel_->disableWriting();
                if (writeCompleteCallback_) {
                    writeCompleteCallback_(shared_from_this());
                }
                if (state_ == kDisconnecting) {
                    shutdownInLoop();
                }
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
    int err = 0;
    socklen_t len = sizeof(err);
    if (::getsockopt(sockFd_, SOL_SOCKET, SO_ERROR, &err, &len) < 0) {
        err = errno;
    }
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

void TcpConnection::send(const void* message, size_t len) {
    if (state_ == kConnected) {
        if (loop_->isInLoopThread()) {
            sendInLoop(message, len);
        } else {
            loop_->runInLoop([this, message, len]() { sendInLoop(message, len); });
        }
    }
}

void TcpConnection::send(Buffer* message) {
    if (state_ == kConnected) {
        if (loop_->isInLoopThread()) {
            sendInLoop(message->peek(), message->readableBytes());
            message->retrieveAll();
        } else {
            loop_->runInLoop([this, message]() {
                sendInLoop(message->peek(), message->readableBytes());
                message->retrieveAll();
            });
        }
    }
}

void TcpConnection::sendInLoop(const std::string& message) {
    sendInLoop(message.data(), message.size());
}

void TcpConnection::sendInLoop(const void* message, size_t len) {
    loop_->assertInLoopThread();
    ssize_t nwrote = 0;
    size_t remaining = len;
    bool faultError = false;

    if (state_ == kDisconnected) {
        return;
    }

    if (!channel_->isWriting() && outputBuffer_.readableBytes() == 0) {
        nwrote = ::write(sockFd_, message, len);
        if (nwrote >= 0) {
            remaining = len - nwrote;
            if (remaining == 0 && writeCompleteCallback_) {
                loop_->queueInLoop([this]() { writeCompleteCallback_(shared_from_this()); });
            }
        } else {
            nwrote = 0;
            if (errno != EWOULDBLOCK) {
                faultError = true;
            }
        }
    }

    if (!faultError && remaining > 0) {
        size_t oldLen = outputBuffer_.readableBytes();
        if (oldLen + remaining >= highWaterMark_ && oldLen < highWaterMark_) {
            loop_->queueInLoop([this]() {
                if (highWaterMarkCallback_) {
                    highWaterMarkCallback_(shared_from_this(), highWaterMark_);
                }
            });
        }
        outputBuffer_.append(static_cast<const char*>(message) + nwrote, remaining);
        if (!channel_->isWriting()) {
            channel_->enableWriting();
        }
    }
}

void TcpConnection::shutdown() {
    if (state_ == kConnected) {
        state_ = kDisconnecting;
        loop_->runInLoop([this]() { shutdownInLoop(); });
    }
}

void TcpConnection::shutdownInLoop() {
    loop_->assertInLoopThread();
    if (!channel_->isWriting()) {
        socket_->shutdownWrite();
    }
}

void TcpConnection::forceClose() {
    if (state_ != kDisconnected) {
        loop_->runInLoop([this]() { forceCloseInLoop(); });
    }
}

void TcpConnection::forceCloseInLoop() {
    loop_->assertInLoopThread();
    if (state_ != kDisconnected) {
        state_ = kDisconnected;
        channel_->disableAll();
        if (closeCallback_) {
            closeCallback_(shared_from_this());
        }
    }
}

void TcpConnection::setTcpNoDelay(bool on) {
    socket_->setTcpNoDelay(on);
}

void TcpConnection::setKeepAlive(bool on) {
    socket_->setKeepAlive(on);
}
