#pragma once

#include <vector>
#include <string>
#include <cstring>

class Buffer {
public:
    Buffer() : buffer_(65536), readIndex_(0), writeIndex_(0) {}

    void append(const char* data, size_t len) {
        if (writeIndex_ + len > buffer_.size()) {
            size_t readable = readableBytes();
            if (readable + len <= buffer_.size()) {
                std::memmove(buffer_.data(), buffer_.data() + readIndex_, readable);
                readIndex_ = 0;
                writeIndex_ = readable;
            } else {
                buffer_.resize(writeIndex_ + len);
            }
        }
        std::memcpy(buffer_.data() + writeIndex_, data, len);
        writeIndex_ += len;
    }

    ssize_t readFd(int fd) {
        char buf[65536];
        ssize_t n = ::read(fd, buf, sizeof(buf));
        if (n > 0) {
            append(buf, n);
        }
        return n;
    }

    std::string retrieveAllAsString() {
        std::string result(buffer_.data() + readIndex_, readableBytes());
        readIndex_ = 0;
        writeIndex_ = 0;
        return result;
    }

    size_t readableBytes() const { return writeIndex_ - readIndex_; }

private:
    std::vector<char> buffer_;
    size_t readIndex_;
    size_t writeIndex_;
};
