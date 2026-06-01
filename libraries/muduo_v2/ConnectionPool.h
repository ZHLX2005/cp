#pragma once

#include "noncopyable.h"
#include "Atomic.h"
#include <memory>
#include <functional>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <chrono>

namespace muduo {

template<typename Connection>
class ConnectionPool : noncopyable {
public:
    using ConnectionCreator = std::function<std::shared_ptr<Connection>()>;
    using ConnectionValidator = std::function<bool(const Connection*)>;
    using ConnectionDeleter = std::function<void(Connection*)>;

    struct PoolConfig {
        size_t minIdle = 4;
        size_t maxIdle = 16;
        size_t maxTotal = 32;
        std::chrono::milliseconds maxWait = std::chrono::seconds(30);
        std::chrono::milliseconds idleTimeout = std::chrono::minutes(5);
    };

    explicit ConnectionPool(const PoolConfig& config) : config_(config) {}

    void setConnectionCreator(ConnectionCreator creator) { creator_ = std::move(creator); }
    void setConnectionValidator(ConnectionValidator validator) { validator_ = std::move(validator); }
    void setConnectionDeleter(ConnectionDeleter deleter) { deleter_ = std::move(deleter); }

    std::shared_ptr<Connection> get() {
        std::unique_lock<std::mutex> lock(mutex_);

        while (idleConnections_.empty() && totalConnections_ >= config_.maxTotal) {
            cv_.wait_for(lock, config_.maxWait, [this] { return !idleConnections_.empty(); });
        }

        if (!idleConnections_.empty()) {
            auto conn = idleConnections_.front();
            idleConnections_.pop();

            if (validator_ && !validator_(conn.get())) {
                destroyConnection(conn);
                return get();
            }

            ++activeCount_;
            return conn;
        }

        if (totalConnections_ < config_.maxTotal) {
            ++totalConnections_;
            auto conn = creator_ ? creator_() : std::make_shared<Connection>();
            ++activeCount_;
            return conn;
        }

        return nullptr;
    }

    void returnConnection(std::shared_ptr<Connection> conn) {
        std::lock_guard<std::mutex> lock(mutex_);

        --activeCount_;

        if (conn) {
            if (validator_ && !validator_(conn.get())) {
                destroyConnection(conn);
            } else if (idleConnections_.size() < config_.maxIdle) {
                idleConnections_.push(conn);
                cv_.notify_one();
            } else {
                destroyConnection(conn);
            }
        }
    }

    void close() {
        std::lock_guard<std::mutex> lock(mutex_);
        while (!idleConnections_.empty()) {
            idleConnections_.front().reset();
            idleConnections_.pop();
        }
        totalConnections_ = 0;
    }

    size_t numIdle() const { return idleConnections_.size(); }
    size_t numActive() const { return activeCount_.load(); }
    size_t numTotal() const { return totalConnections_; }

private:
    void destroyConnection(std::shared_ptr<Connection> conn) {
        if (deleter_) {
            deleter_(conn.get());
        }
        conn.reset();
        --totalConnections_;
    }

    PoolConfig config_;
    ConnectionCreator creator_;
    ConnectionValidator validator_;
    ConnectionDeleter deleter_;

    std::queue<std::shared_ptr<Connection>> idleConnections_;
    AtomicInt64 activeCount_{0};
    size_t totalConnections_ = 0;

    std::mutex mutex_;
    std::condition_variable cv_;
};

// RAII Guard for connection
template<typename Pool, typename Connection>
class ConnectionGuard {
public:
    ConnectionGuard(Pool* pool, std::shared_ptr<Connection> conn)
        : pool_(pool), conn_(std::move(conn)) {}

    ~ConnectionGuard() {
        if (pool_ && conn_) {
            pool_->returnConnection(conn_);
        }
    }

    Connection* get() const { return conn_.get(); }
    Connection* operator->() const { return conn_.get(); }
    Connection& operator*() const { return *conn_; }

    ConnectionGuard(const ConnectionGuard&) = delete;
    ConnectionGuard& operator=(const ConnectionGuard&) = delete;

private:
    Pool* pool_;
    std::shared_ptr<Connection> conn_;
};

} // namespace muduo
