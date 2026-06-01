#include "InetAddress.h"
#include <cstring>
#include <arpa/inet.h>
#include <netdb.h>

InetAddress::InetAddress(uint16_t port, bool loopbackOnly) {
    memset(&addr_, 0, sizeof(addr_));
    addr_.sin_family = AF_INET;
    addr_.sin_port = htons(port);
    in_addr_t ip = loopbackOnly ? INADDR_LOOPBACK : INADDR_ANY;
    addr_.sin_addr.s_addr = htonl(ip);
}

InetAddress::InetAddress(const std::string& ip, uint16_t port) {
    memset(&addr_, 0, sizeof(addr_));
    addr_.sin_family = AF_INET;
    addr_.sin_port = htons(port);
    if (inet_pton(AF_INET, ip.c_str(), &addr_.sin_addr) <= 0) {
        addr_.sin_addr.s_addr = INADDR_ANY;
    }
}

InetAddress::InetAddress(const struct sockaddr_in& addr) : addr_(addr) {}

std::string InetAddress::toIp() const {
    char buf[INET_ADDRSTRLEN];
    inet_ntop(AF_INET, &addr_.sin_addr, buf, sizeof(buf));
    return buf;
}

std::string InetAddress::toIpPort() const {
    return toIp() + ":" + std::to_string(ntohs(addr_.sin_port));
}

uint16_t InetAddress::toPort() const {
    return ntohs(addr_.sin_port);
}

bool InetAddress::resolve(const std::string& hostname, InetAddress* result) {
    struct hostent he;
    struct hostent* result_ptr = nullptr;
    char buf[1024];
    int herror = 0;

#ifdef GETHOSTBYNAME_R_ARGS
    struct hostent he_copy;
    int ret = gethostbyname_r(hostname.c_str(), &he_copy, buf, sizeof(buf),
                               &result_ptr, &herror);
#else
    result_ptr = gethostbyname(hostname.c_str());
    (void)buf;
    (void)herror;
#endif

    if (result_ptr == nullptr) {
        return false;
    }

    result->addr_ = *reinterpret_cast<struct sockaddr_in*>(result_ptr->h_addr);
    return true;
}
