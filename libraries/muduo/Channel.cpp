#include "Channel.h"
#include "EventLoop.h"
#include <sys/epoll.h>
#include <iostream>

const int Channel::kNoneEvent = 0;
const int Channel::kReadEvent = EPOLLIN | EPOLLPRI;
const int Channel::kWriteEvent = EPOLLOUT;

Channel::Channel(EventLoop* loop, int fd)
    : loop_(loop), fd_(fd), events_(0), revents_(0) {}

Channel::~Channel() {
    // assert(!eventHandling_);
}

void Channel::enableReading() {
    events_ |= kReadEvent;
    loop_->updateChannel(this);
}

void Channel::enableWriting() {
    events_ |= kWriteEvent;
    loop_->updateChannel(this);
}

void Channel::disableWriting() {
    events_ &= ~kWriteEvent;
    loop_->updateChannel(this);
}

void Channel::disableAll() {
    events_ = kNoneEvent;
    loop_->updateChannel(this);
}

void Channel::handleEvent() {
    if (revents_ & (EPOLLIN | EPOLLPRI)) {
        if (readCallback_) readCallback_();
    }
    if (revents_ & (EPOLLOUT)) {
        if (writeCallback_) writeCallback_();
    }
    if (revents_ & (EPOLLHUP | EPOLLRDHUP)) {
        if (closeCallback_) closeCallback_();
    }
    if (revents_ & (EPOLLERR)) {
        if (errorCallback_) errorCallback_();
    }
}

void Channel::remove() {
    loop_->removeChannel(this);
}
