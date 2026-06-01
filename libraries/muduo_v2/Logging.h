#pragma once

#include <cstdio>
#include <cstring>
#include <ctime>
#include <sys/time.h>
#include <string>
#include <stdarg.h>

namespace muduo {

class Logger {
public:
    enum LogLevel {
        TRACE = 0,
        DEBUG = 1,
        INFO = 2,
        WARN = 3,
        ERROR = 4,
        FATAL = 5,
    };

    static Logger& instance() {
        static Logger logger;
        return logger;
    }

    void setLevel(LogLevel level) { level_ = level; }
    LogLevel level() const { return level_; }

    void log(LogLevel level, const char* file, int line, const char* func, const char* fmt, ...) {
        if (level < level_) return;

        char timebuf[64];
        formatTime(timebuf, sizeof(timebuf));

        char msg[4096];
        va_list args;
        va_start(args, fmt);
        vsnprintf(msg, sizeof(msg), fmt, args);
        va_end(args);

        const char* filename = strrchr(file, '/');
        filename = filename ? filename + 1 : file;

        fprintf(stdout, "[%s] [%s] [%s:%d:%s] %s\n",
                timebuf, levelToString(level), filename, line, func, msg);

        if (level == FATAL) {
            fflush(stdout);
            abort();
        }
    }

private:
    Logger() : level_(INFO) {}

    void formatTime(char* buf, size_t len) {
        struct timeval tv;
        gettimeofday(&tv, nullptr);
        struct tm tm;
        localtime_r(&tv.tv_sec, &tm);
        int ms = tv.tv_usec / 1000;
        snprintf(buf, len, "%04d-%02d-%02d %02d:%02d:%02d.%03d",
                 tm.tm_year + 1900, tm.tm_mon + 1, tm.tm_mday,
                 tm.tm_hour, tm.tm_min, tm.tm_sec, ms);
    }

    const char* levelToString(LogLevel level) {
        switch (level) {
            case TRACE: return "TRACE";
            case DEBUG: return "DEBUG";
            case INFO:  return "INFO ";
            case WARN:  return "WARN ";
            case ERROR: return "ERROR";
            case FATAL: return "FATAL";
            default: return "UNKNOWN";
        }
    }

    LogLevel level_;
};

#define LOG_TRACE(...) \
    muduo::Logger::instance().log(muduo::Logger::TRACE, __FILE__, __LINE__, __FUNCTION__, __VA_ARGS__)
#define LOG_DEBUG(...) \
    muduo::Logger::instance().log(muduo::Logger::DEBUG, __FILE__, __LINE__, __FUNCTION__, __VA_ARGS__)
#define LOG_INFO(...) \
    muduo::Logger::instance().log(muduo::Logger::INFO, __FILE__, __LINE__, __FUNCTION__, __VA_ARGS__)
#define LOG_WARN(...) \
    muduo::Logger::instance().log(muduo::Logger::WARN, __FILE__, __LINE__, __FUNCTION__, __VA_ARGS__)
#define LOG_ERROR(...) \
    muduo::Logger::instance().log(muduo::Logger::ERROR, __FILE__, __LINE__, __FUNCTION__, __VA_ARGS__)
#define LOG_FATAL(...) \
    muduo::Logger::instance().log(muduo::Logger::FATAL, __FILE__, __LINE__, __FUNCTION__, __VA_ARGS__)

} // namespace muduo
