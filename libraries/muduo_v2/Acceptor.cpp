#include "Acceptor.h"
#include "EventLoop.h"
#include "Timestamp.h"
#include <iostream>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <fcntl.h>

Acceptor::Acceptor(EventLoop* loop, const InetAddress& listenAddr, bool reuseport)
    : loop_(loop),
      listenFd_(::socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0)),
      acceptChannel_(loop, listenFd_),
      listening_(false),
      idleFd_(::open("/dev/null", O_RDONLY | O_CLOEXEC)) {
    if (listenFd_ < 0) {
        throw std::runtime_error("socket create failed");
    }

    int opt = 1;
    setsockopt(listenFd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#ifdef SO_REUSEPORT
    if (reuseport) {
        setsockopt(listenFd_, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(opt));
    }
#endif
    if (bind(listenFd_, (const struct sockaddr*)listenAddr.getSockAddr(),
             sizeof(struct sockaddr_in)) < 0) {
        close(listenFd_);
        throw std::runtime_error("bind failed");
    }

    acceptChannel_.setReadCallback([this](Timestamp) { handleRead(); });
}

Acceptor::~Acceptor() {
    acceptChannel_.disableAll();
    acceptChannel_.remove();
    ::close(listenFd_);
    ::close(idleFd_);
}

void Acceptor::listen() {
    if (::listen(listenFd_, SOMAXCONN) < 0) {
        throw std::runtime_error("listen failed");
    }
    acceptChannel_.enableReading();
    listening_ = true;
}

void Acceptor::handleRead() {
    struct sockaddr_in addr;
    socklen_t len = sizeof(addr);
    while (true) {
        int connFd = accept4(listenFd_, (struct sockaddr*)&addr, &len,
                             SOCK_NONBLOCK | SOCK_CLOEXEC);
        if (connFd < 0) {
            int savedErrno = errno;
            if (savedErrno == EAGAIN || savedErrno == EWOULDBLOCK) {
                break;
            }
            if (savedErrno == EMFILE) {
                ::close(idleFd_);
                idleFd_ = accept(listenFd_, nullptr, nullptr);
                ::close(idleFd_);
                idleFd_ = ::open("/dev/null", O_RDONLY | O_CLOEXEC);
                continue;
            }
            break;
        }

        if (newConnectionCallback_) {
            InetAddress peerAddr(addr);
            newConnectionCallback_(connFd, peerAddr);
        } else {
            ::close(connFd);
        }
        break;
    }
}
