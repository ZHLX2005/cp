#include "EPoller.h"
#include "Channel.h"
#include "EventLoop.h"
#include <cerrno>
#include <cstring>

EPoller::EPoller(EventLoop* loop)
    : epollFd_(::epoll_create1(EPOLL_CLOEXEC)),
      events_(kInitEventListSize),
      ownerLoop_(loop) {
    if (epollFd_ < 0) {
        throw std::runtime_error("epoll_create1 failed");
    }
}

EPoller::~EPoller() {
    ::close(epollFd_);
}

Timestamp EPoller::poll(int timeoutMs, ChannelList* activeChannels) {
    int numEvents = ::epoll_wait(epollFd_, events_.data(),
                                  static_cast<int>(events_.size()), timeoutMs);
    int savedErrno = errno;
    if (numEvents > 0) {
        fillActiveChannels(numEvents, activeChannels);
    } else if (numEvents == 0) {
        // timeout, nothing happened
    } else {
        if (savedErrno != EINTR) {
            errno = savedErrno;
        }
    }
    return Timestamp::now();
}

void EPoller::fillActiveChannels(int numEvents, ChannelList* activeChannels) const {
    for (int i = 0; i < numEvents; ++i) {
        Channel* ch = static_cast<Channel*>(events_[i].data.ptr);
        ch->set_revents(events_[i].events);
        activeChannels->push_back(ch);
    }
    if (static_cast<size_t>(numEvents) == events_.size()) {
        const_cast<EPoller*>(this)->events_.resize(events_.size() * 2);
    }
}

void EPoller::updateChannel(Channel* channel) {
    if (channel->index() < 0) {
        // assert(channel->index() == -1);
        struct epoll_event ev;
        ev.events = channel->events();
        ev.data.ptr = channel;
        channel->set_index(events_.size());
        events_.push_back(ev);
        channels_[channel->fd()] = channel;
    } else {
        update(EPOLL_CTL_MOD, channel);
    }
}

void EPoller::removeChannel(Channel* channel) {
    channels_.erase(channel->fd());
    update(EPOLL_CTL_DEL, channel);
    channel->set_index(-1);
}

bool EPoller::hasChannel(Channel* channel) const {
    auto it = channels_.find(channel->fd());
    return it != channels_.end() && it->second == channel;
}

void EPoller::update(int operation, Channel* channel) {
    struct epoll_event ev;
    ev.events = channel->events();
    ev.data.ptr = channel;
    int fd = channel->fd();
    if (::epoll_ctl(epollFd_, operation, fd, &ev) < 0) {
        if (operation == EPOLL_CTL_DEL) {
            // log error
        } else {
            // log error
        }
    }
}

void EPoller::assertInLoopThread() const {
    ownerLoop_->assertInLoopThread();
}
