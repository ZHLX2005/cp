#include "TcpClient.h"
#include "Connector.h"
#include "EventLoop.h"
#include "Logging.h"

TcpClient::TcpClient(EventLoop* loop, const InetAddress& serverAddr, const std::string& name)
    : loop_(loop),
      name_(name),
      serverAddr_(serverAddr),
      retry_(false),
      connect_(true),
      nextConnId_(1),
      connector_(new Connector(loop, serverAddr)) {
    connector_->setNewConnectionCallback(
        [this](int sockFd) { newConnection(sockFd, InetAddress(0)); });
}

TcpClient::~TcpClient() {
    TcpConnectionPtr conn;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        conn = connection_;
    }
    if (conn) {
        loop_->runInLoop([conn]() { conn->connectDestroyed(); });
    }
}

void TcpClient::connect() {
    LOG_INFO("TcpClient::connect - connecting to %s", serverAddr_.toIpPort().c_str());
    connector_->start();
}

void TcpClient::disconnect() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (connection_) {
            connection_->shutdown();
        }
    }
}

void TcpClient::stop() {
    connector_->stop();
}

void TcpClient::newConnection(int sockFd, const InetAddress& peerAddr) {
    loop_->assertInLoopThread();
    char buf[64];
    snprintf(buf, sizeof(buf), "-%s#%d", name_.c_str(), nextConnId_);
    ++nextConnId_;
    std::string connName = name_ + buf;

    TcpConnectionPtr conn = std::make_shared<TcpConnection>(loop_, connName, sockFd,
                                                           InetAddress(0), serverAddr_);

    conn->setConnectionCallback(connectionCallback_);
    conn->setMessageCallback(messageCallback_);
    conn->setWriteCompleteCallback(writeCompleteCallback_);
    conn->setCloseCallback([this](const TcpConnectionPtr& c) { removeConnection(c); });

    {
        std::lock_guard<std::mutex> lock(mutex_);
        connection_ = conn;
    }

    conn->connectEstablished();
}

void TcpClient::removeConnection(const TcpConnectionPtr& conn) {
    loop_->runInLoop([this, conn]() {
        {
            std::lock_guard<std::mutex> lock(mutex_);
            connection_.reset();
        }
        conn->connectDestroyed();

        if (retry_ && connect_) {
            LOG_INFO("TcpClient::removeConnection - reconnecting");
            connector_->restart();
        }
    });
}
