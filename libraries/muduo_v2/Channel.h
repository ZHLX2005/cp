#pragma once

#include "noncopyable.h"
#include "Timestamp.h"
#include <functional>
#include <string>
#include <sys/epoll.h>

class EventLoop;

class Channel : noncopyable {
public:
    using EventCallback = std::function<void()>;
    using ReadEventCallback = std::function<void(Timestamp)>;

    Channel(EventLoop* loop, int fd);
    ~Channel();

    int fd() const { return fd_; }
    int events() const { return events_; }
    void set_revents(int revt) { revents_ = revt; }

    int index() const { return index_; }
    void set_index(int idx) { index_ = idx; }

    bool isNoneEvent() const { return events_ == kNoneEvent; }
    bool isWriting() const { return events_ & kWriteEvent; }
    bool isReading() const { return events_ & (kReadEvent | kPriEvent); }

    void enableReading();
    void enableWriting();
    void disableWriting();
    void disableAll();

    void setReadCallback(const ReadEventCallback& cb) { readCallback_ = cb; }
    void setWriteCallback(const EventCallback& cb) { writeCallback_ = cb; }
    void setCloseCallback(const EventCallback& cb) { closeCallback_ = cb; }
    void setErrorCallback(const EventCallback& cb) { errorCallback_ = cb; }

    void handleEvent(Timestamp receiveTime);
    void remove();

    std::string debugInfo() const;

private:
    void update();

    static const int kNoneEvent;
    static const int kReadEvent;
    static const int kWriteEvent;
    static const int kPriEvent;

    EventLoop* loop_;
    const int fd_;
    int events_ = 0;
    int revents_ = 0;
    int index_ = -1;
    bool logHup_ = true;

    ReadEventCallback readCallback_;
    EventCallback writeCallback_;
    EventCallback closeCallback_;
    EventCallback errorCallback_;
};
