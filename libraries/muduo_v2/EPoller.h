#pragma once

#include "noncopyable.h"
#include "Channel.h"
#include <vector>
#include <map>
#include <sys/epoll.h>

class Channel;
class Timestamp;

class EPoller : noncopyable {
public:
    using ChannelList = std::vector<Channel*>;
    using ChannelMap = std::map<int, Channel*>;

    EPoller(EventLoop* loop);
    ~EPoller();

    Timestamp poll(int timeoutMs, ChannelList* activeChannels);

    void updateChannel(Channel* channel);
    void removeChannel(Channel* channel);
    bool hasChannel(Channel* channel) const;

    void assertInLoopThread() const;

private:
    void fillActiveChannels(int numEvents, ChannelList* activeChannels) const;
    void update(int operation, Channel* channel);

    static const int kInitEventListSize = 16;

    int epollFd_;
    std::vector<struct epoll_event> events_;
    ChannelMap channels_;
    EventLoop* ownerLoop_;
};
