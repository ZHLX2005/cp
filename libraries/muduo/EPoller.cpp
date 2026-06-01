#include "EPoller.h"
#include "Channel.h"
#include <cassert>
#include <stdexcept>
#include <unistd.h>

EPoller::EPoller() : epollFd_(epoll_create1(EPOLL_CLOEXEC)), events_(16) {
    if (epollFd_ < 0) {
        throw std::runtime_error("epoll_create1 failed");
    }
}

EPoller::~EPoller() {
    close(epollFd_);
}

void EPoller::poll(int timeoutMs, ChannelList* activeChannels) {
    int numEvents = epoll_wait(epollFd_, events_.data(),
                                static_cast<int>(events_.size()), timeoutMs);
    if (numEvents > 0) {
        fillActiveChannels(numEvents, activeChannels);
    }
}

void EPoller::fillActiveChannels(int numEvents, ChannelList* activeChannels) const {
    for (int i = 0; i < numEvents; ++i) {
        Channel* ch = static_cast<Channel*>(events_[i].data.ptr);
        ch->set_revents(events_[i].events);
        activeChannels->push_back(ch);
    }
}

void EPoller::updateChannel(Channel* channel) {
    int fd = channel->fd();
    if (channels_.find(fd) == channels_.end()) {
        channels_[fd] = channel;
        struct epoll_event ev;
        ev.events = channel->events();
        ev.data.ptr = channel;
        epoll_ctl(epollFd_, EPOLL_CTL_ADD, fd, &ev);
    } else {
        struct epoll_event ev;
        ev.events = channel->events();
        ev.data.ptr = channel;
        epoll_ctl(epollFd_, EPOLL_CTL_MOD, fd, &ev);
    }
}

void EPoller::removeChannel(Channel* channel) {
    int fd = channel->fd();
    auto it = channels_.find(fd);
    if (it != channels_.end()) {
        channels_.erase(it);
        epoll_ctl(epollFd_, EPOLL_CTL_DEL, fd, nullptr);
    }
}
