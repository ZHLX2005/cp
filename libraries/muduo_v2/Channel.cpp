#include "Channel.h"
#include "EventLoop.h"
#include <iostream>

const int Channel::kNoneEvent = 0;
const int Channel::kReadEvent = EPOLLIN | EPOLLPRI;
const int Channel::kWriteEvent = EPOLLOUT;
const int Channel::kPriEvent = 0;

Channel::Channel(EventLoop* loop, int fd)
    : loop_(loop), fd_(fd), events_(0), revents_(0) {}

Channel::~Channel() {
    if (loop_->isInLoopThread()) {
        // assert(!eventHandling_);
    }
}

void Channel::enableReading() {
    events_ |= (kReadEvent | kPriEvent);
    update();
}

void Channel::enableWriting() {
    events_ |= kWriteEvent;
    update();
}

void Channel::disableWriting() {
    events_ &= ~kWriteEvent;
    update();
}

void Channel::disableAll() {
    events_ = kNoneEvent;
    update();
}

void Channel::handleEvent(Timestamp receiveTime) {
    if (revents_ & (EPOLLIN | EPOLLPRI | EPOLLRDHUP)) {
        if (readCallback_) {
            readCallback_(receiveTime);
        }
    }
    if (revents_ & EPOLLOUT) {
        if (writeCallback_) {
            writeCallback_();
        }
    }
    if (revents_ & (EPOLLHUP | EPOLLERR)) {
        if (revents_ & EPOLLHUP) {
            if (logHup_) {
                std::cerr << "Channel::handle_event EPOLLHUP\n";
            }
        }
        if (errorCallback_) {
            errorCallback_();
        }
    }
}

void Channel::remove() {
    loop_->removeChannel(this);
}

void Channel::update() {
    loop_->updateChannel(this);
}

std::string Channel::debugInfo() const {
    return "fd=" + std::to_string(fd_);
}
