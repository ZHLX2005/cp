#pragma once

#include "noncopyable.h"
#include <vector>
#include <map>
#include <sys/epoll.h>

class Channel;

class EPoller : noncopyable {
public:
    using ChannelList = std::vector<Channel*>;

    EPoller();
    ~EPoller();

    void poll(int timeoutMs, ChannelList* activeChannels);
    void updateChannel(Channel* channel);
    void removeChannel(Channel* channel);

private:
    void fillActiveChannels(int numEvents, ChannelList* activeChannels) const;

    int epollFd_;
    std::vector<struct epoll_event> events_;
    std::map<int, Channel*> channels_;
};
