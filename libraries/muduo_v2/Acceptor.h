#pragma once

#include "noncopyable.h"
#include "Channel.h"
#include "InetAddress.h"
#include <functional>

class EventLoop;

class Acceptor : noncopyable {
public:
    using NewConnectionCallback = std::function<void(int sockFd, const InetAddress&)>;

    Acceptor(EventLoop* loop, const InetAddress& listenAddr, bool reuseport = true);
    ~Acceptor();

    void setNewConnectionCallback(const NewConnectionCallback& cb) {
        newConnectionCallback_ = cb;
    }

    bool listening() const { return listening_; }
    void listen();

private:
    void handleRead();

    EventLoop* loop_;
    int listenFd_;
    Channel acceptChannel_;
    NewConnectionCallback newConnectionCallback_;
    bool listening_;
    int idleFd_;
};
