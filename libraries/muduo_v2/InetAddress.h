#pragma once

#include <netinet/in.h>
#include <string>

class InetAddress {
public:
    explicit InetAddress(uint16_t port, bool loopbackOnly = false);
    InetAddress(const std::string& ip, uint16_t port);
    explicit InetAddress(const struct sockaddr_in& addr);

    const struct sockaddr_in* getSockAddr() const { return &addr_; }
    struct sockaddr_in* getSockAddr() { return &addr_; }

    std::string toIp() const;
    std::string toIpPort() const;
    uint16_t toPort() const;

    static bool resolve(const std::string& hostname, InetAddress* result);

private:
    struct sockaddr_in addr_;
};
