#pragma once

#include "noncopyable.h"
#include "Channel.h"
#include "InetAddress.h"
#include "Timestamp.h"
#include <memory>
#include <string>
#include <atomic>

class EventLoop;
class TcpConnection;
using TcpConnectionPtr = std::shared_ptr<TcpConnection>;

class TcpConnection : noncopyable,
                       public std::enable_shared_from_this<TcpConnection> {
public:
    using MessageCallback = std::function<void(const TcpConnectionPtr&, const char* data, ssize_t len)>;
    using WriteCompleteCallback = std::function<void(const TcpConnectionPtr&)>;
    using ConnectionCallback = std::function<void(const TcpConnectionPtr&)>;
    using CloseCallback = std::function<void(const TcpConnectionPtr&)>;

    TcpConnection(EventLoop* loop, const std::string& name, int sockFd,
                  const InetAddress& localAddr, const InetAddress& peerAddr);
    ~TcpConnection();

    const std::string& name() const { return name_; }
    EventLoop* getLoop() const { return loop_; }
    bool connected() const { return state_ == kConnected; }

    void setMessageCallback(const MessageCallback& cb) { messageCallback_ = cb; }
    void setWriteCompleteCallback(const WriteCompleteCallback& cb) { writeCompleteCallback_ = cb; }
    void setConnectionCallback(const ConnectionCallback& cb) { connectionCallback_ = cb; }
    void setCloseCallback(const CloseCallback& cb) { closeCallback_ = cb; }

    void connectEstablished();
    void connectDestroyed();

    void send(const std::string& message);
    void shutdown();

private:
    enum State { kDisconnected, kConnecting, kConnected, kDisconnecting };

    void handleRead(Timestamp receiveTime);
    void handleWrite();
    void handleClose();
    void handleError();

    void sendInLoop(const std::string& message);
    void shutdownInLoop();

    EventLoop* loop_;
    std::string name_;
    std::atomic<int> state_;
    int sockFd_;
    Channel* channel_;
    InetAddress localAddr_;
    InetAddress peerAddr_;

    MessageCallback messageCallback_;
    WriteCompleteCallback writeCompleteCallback_;
    ConnectionCallback connectionCallback_;
    CloseCallback closeCallback_;
};
