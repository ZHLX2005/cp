#include "Acceptor.h"
#include "EventLoop.h"
#include <iostream>
#include <unistd.h>
#include <sys/socket.h>

Acceptor::Acceptor(EventLoop* loop, const InetAddress& listenAddr)
    : loop_(loop), listenFd_(-1), acceptChannel_(nullptr), listening_(false) {
    listenFd_ = socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    if (listenFd_ < 0) {
        throw std::runtime_error("socket failed");
    }

    int opt = 1;
    setsockopt(listenFd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    if (bind(listenFd_, (const struct sockaddr*)listenAddr.getSockAddr(), sizeof(struct sockaddr_in)) < 0) {
        close(listenFd_);
        throw std::runtime_error("bind failed");
    }

    acceptChannel_ = new Channel(loop, listenFd_);
    acceptChannel_->setReadCallback([this]() { handleRead(); });
}

Acceptor::~Acceptor() {
    delete acceptChannel_;
    if (listenFd_ >= 0) close(listenFd_);
}

void Acceptor::listen() {
    if (::listen(listenFd_, SOMAXCONN) < 0) {
        throw std::runtime_error("listen failed");
    }
    acceptChannel_->enableReading();
    listening_ = true;
}

void Acceptor::handleRead() {
    struct sockaddr_in addr;
    socklen_t len = sizeof(addr);
    int connFd = accept4(listenFd_, (struct sockaddr*)&addr, &len,
                         SOCK_NONBLOCK | SOCK_CLOEXEC);
    if (connFd >= 0) {
        InetAddress peerAddr(addr);
        if (newConnectionCallback_) {
            newConnectionCallback_(connFd, peerAddr);
        } else {
            close(connFd);
        }
    }
}
