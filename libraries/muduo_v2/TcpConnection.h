#pragma once

#include "noncopyable.h"
#include "InetAddress.h"
#include "Timestamp.h"
#include "Buffer.h"
#include "Channel.h"
#include <memory>
#include <string>
#include <atomic>

class EventLoop;
class Socket;
class TcpConnection;

using TcpConnectionPtr = std::shared_ptr<TcpConnection>;

class TcpConnection : noncopyable,
                       public std::enable_shared_from_this<TcpConnection> {
public:
    using MessageCallback = std::function<void(const TcpConnectionPtr&, Buffer*, Timestamp)>;
    using WriteCompleteCallback = std::function<void(const TcpConnectionPtr&)>;
    using ConnectionCallback = std::function<void(const TcpConnectionPtr&)>;
    using CloseCallback = std::function<void(const TcpConnectionPtr&)>;
    using HighWaterMarkCallback = std::function<void(const TcpConnectionPtr&, size_t)>;

    TcpConnection(EventLoop* loop,
                   const std::string& name,
                   int sockFd,
                   const InetAddress& localAddr,
                   const InetAddress& peerAddr);
    ~TcpConnection();

    const std::string& name() const { return name_; }
    EventLoop* getLoop() const { return loop_; }
    const InetAddress& localAddress() const { return localAddr_; }
    const InetAddress& peerAddress() const { return peerAddr_; }
    bool connected() const { return state_ == kConnected; }
    bool disconnected() const { return state_ == kDisconnected; }

    void setMessageCallback(const MessageCallback& cb) { messageCallback_ = cb; }
    void setWriteCompleteCallback(const WriteCompleteCallback& cb) { writeCompleteCallback_ = cb; }
    void setConnectionCallback(const ConnectionCallback& cb) { connectionCallback_ = cb; }
    void setCloseCallback(const CloseCallback& cb) { closeCallback_ = cb; }
    void setHighWaterMarkCallback(const HighWaterMarkCallback& cb, size_t mark) {
        highWaterMarkCallback_ = cb;
        highWaterMark_ = mark;
    }

    void connectEstablished();
    void connectDestroyed();

    void send(const std::string& message);
    void send(const void* message, size_t len);
    void send(Buffer* message);
    void shutdown();
    void forceClose();

    void setTcpNoDelay(bool on);
    void setKeepAlive(bool on);

private:
    enum State { kDisconnected, kConnecting, kConnected, kDisconnecting };

    void handleRead(Timestamp receiveTime);
    void handleWrite();
    void handleClose();
    void handleError();

    void sendInLoop(const void* message, size_t len);
    void sendInLoop(const std::string& message);
    void shutdownInLoop();
    void forceCloseInLoop();

    EventLoop* loop_;
    const std::string name_;
    std::atomic<State> state_;
    int sockFd_;
    std::unique_ptr<Socket> socket_;
    std::unique_ptr<Channel> channel_;
    const InetAddress localAddr_;
    const InetAddress peerAddr_;

    Buffer inputBuffer_;
    Buffer outputBuffer_;
    size_t highWaterMark_ = 64 * 1024 * 1024;

    MessageCallback messageCallback_;
    WriteCompleteCallback writeCompleteCallback_;
    ConnectionCallback connectionCallback_;
    CloseCallback closeCallback_;
    HighWaterMarkCallback highWaterMarkCallback_;

    std::atomic<bool> reading_;
};
