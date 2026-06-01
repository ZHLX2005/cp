#pragma once

#include <netinet/in.h>
#include <string>

class InetAddress {
public:
    explicit InetAddress(uint16_t port);
    InetAddress(const std::string& ip, uint16_t port);
    explicit InetAddress(const struct sockaddr_in& addr);

    const struct sockaddr_in* getSockAddr() const { return &addr_; }
    struct sockaddr_in* getSockAddr() { return &addr_; }

private:
    struct sockaddr_in addr_;
};
