#pragma once

#include "noncopyable.h"
#include "Channel.h"
#include "InetAddress.h"
#include <functional>
#include <memory>

class EventLoop;

class Connector : noncopyable {
public:
    using NewConnectionCallback = std::function<void(int sockFd)>;

    Connector(EventLoop* loop, const InetAddress& serverAddr);
    ~Connector();

    void setNewConnectionCallback(const NewConnectionCallback& cb) { newConnectionCallback_ = cb; }

    void start();
    void restart();
    void stop();

    bool isConnected() const { return state_ == kConnected; }
    const InetAddress& serverAddress() const { return serverAddr_; }

private:
    enum State { kDisconnected, kConnecting, kConnected };

    void setState(State s) { state_ = s; }
    void startInLoop();
    void connect();
    void connecting();
    void handleWrite();
    void handleError();
    void retry(int sockFd);

    static int createNonblockingSocket();

    EventLoop* loop_;
    const InetAddress serverAddr_;
    State state_;
    bool connect_;
    int sockFd_;
    std::unique_ptr<Channel> channel_;
    NewConnectionCallback newConnectionCallback_;
};
