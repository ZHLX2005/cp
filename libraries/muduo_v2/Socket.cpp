#include "Socket.h"
#include "InetAddress.h"
#include <unistd.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <sys/socket.h>

Socket::~Socket() {
    ::close(sockFd_);
}

void Socket::bindAddress(const InetAddress& localAddr) {
    if (::bind(sockFd_, (const struct sockaddr*)localAddr.getSockAddr(),
               sizeof(struct sockaddr_in)) < 0) {
        // log
    }
}

void Socket::listen() {
    if (::listen(sockFd_, SOMAXCONN) < 0) {
        // log
    }
}

int Socket::accept(InetAddress* peerAddr) {
    struct sockaddr_in addr;
    socklen_t len = sizeof(addr);
    int connFd = ::accept4(sockFd_, (struct sockaddr*)&addr, &len,
                            SOCK_NONBLOCK | SOCK_CLOEXEC);
    if (connFd < 0) {
        return -1;
    }
    *peerAddr = InetAddress(addr);
    return connFd;
}

void Socket::shutdownWrite() {
    if (::shutdown(sockFd_, SHUT_WR) < 0) {
        // log
    }
}

void Socket::setTcpNoDelay(bool on) {
    int opt = on ? 1 : 0;
    ::setsockopt(sockFd_, IPPROTO_TCP, TCP_NODELAY, &opt, sizeof(opt));
}

void Socket::setReuseAddr(bool on) {
    int opt = on ? 1 : 0;
    ::setsockopt(sockFd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
}

void Socket::setReusePort(bool on) {
#ifdef SO_REUSEPORT
    int opt = on ? 1 : 0;
    ::setsockopt(sockFd_, SOL_SOCKET, SO_REUSEPORT, &opt, sizeof(opt));
#endif
}

void Socket::setKeepAlive(bool on) {
    int opt = on ? 1 : 0;
    ::setsockopt(sockFd_, SOL_SOCKET, SO_KEEPALIVE, &opt, sizeof(opt));
}
