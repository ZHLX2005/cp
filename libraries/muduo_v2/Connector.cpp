#include "Connector.h"
#include "EventLoop.h"
#include "Socket.h"
#include "Logging.h"
#include <errno.h>
#include <unistd.h>
#include <netinet/in.h>
#include <netinet/tcp.h>

Connector::Connector(EventLoop* loop, const InetAddress& serverAddr)
    : loop_(loop),
      serverAddr_(serverAddr),
      state_(kDisconnected),
      connect_(false),
      sockFd_(-1) {
}

Connector::~Connector() {
    if (sockFd_ >= 0) {
        ::close(sockFd_);
    }
}

int Connector::createNonblockingSocket() {
    int sockFd = ::socket(AF_INET, SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC, 0);
    if (sockFd < 0) {
        LOG_ERROR("socket create failed: %s", strerror(errno));
    }
    return sockFd;
}

void Connector::start() {
    connect_ = true;
    loop_->runInLoop([this]() { startInLoop(); });
}

void Connector::startInLoop() {
    if (connect_) {
        connect();
    } else {
        LOG_DEBUG("Connector::startInLoop - not connecting");
    }
}

void Connector::connect() {
    int sockFd = createNonblockingSocket();
    if (sockFd < 0) {
        return;
    }

    int ret = ::connect(sockFd, (const struct sockaddr*)serverAddr_.getSockAddr(),
                        sizeof(struct sockaddr_in));
    if (ret < 0) {
        if (errno != EINPROGRESS) {
            LOG_WARN("connect failed: %s", strerror(errno));
            ::close(sockFd);
            return;
        }
    }

    sockFd_ = sockFd;
    setState(kConnecting);

    channel_.reset(new Channel(loop_, sockFd_));
    channel_->setWriteCallback([this]() { handleWrite(); });
    channel_->setErrorCallback([this]() { handleError(); });
    channel_->enableWriting();
}

void Connector::restart() {
    loop_->assertInLoopThread();
    if (state_ == kConnected) {
        return;
    }
    setState(kDisconnected);
    if (connect_) {
        startInLoop();
    }
}

void Connector::stop() {
    connect_ = false;
    loop_->runInLoop([this]() {
        if (state_ == kConnecting) {
            if (channel_) {
                channel_->disableAll();
                channel_->remove();
            }
        }
    });
}

void Connector::handleWrite() {
    if (state_ == kConnecting) {
        if (channel_) {
            channel_->disableWriting();
        }

        int err = 0;
        socklen_t len = sizeof(err);
        if (::getsockopt(sockFd_, SOL_SOCKET, SO_ERROR, &err, &len) < 0) {
            err = errno;
        }
        if (err) {
            LOG_WARN("connect error: %s", strerror(err));
            retry(sockFd_);
        } else {
            setState(kConnected);
            if (newConnectionCallback_) {
                newConnectionCallback_(sockFd_);
            }
        }
    }
}

void Connector::handleError() {
    int err = 0;
    socklen_t len = sizeof(err);
    if (::getsockopt(sockFd_, SOL_SOCKET, SO_ERROR, &err, &len) < 0) {
        err = errno;
    }
    LOG_ERROR("connector error: %s", strerror(err));
    retry(sockFd_);
}

void Connector::retry(int sockFd) {
    if (sockFd >= 0) {
        ::close(sockFd);
    }
    if (connect_) {
        LOG_INFO("retry connecting to %s in %ds",
                 serverAddr_.toIpPort().c_str(), 3);
        loop_->runAfter(3.0, [this]() { startInLoop(); });
    }
}
