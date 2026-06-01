cmake_minimum_required(VERSION 3.16)
project(muduo_v2 CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O2 -Wall -pthread")

add_executable(echo_server
    main.cpp
    EventLoop.cpp
    Channel.cpp
    EPoller.cpp
    Acceptor.cpp
    Socket.cpp
    TcpConnection.cpp
    TcpServer.cpp
    ThreadPool.cpp
    TimerQueue.cpp
    Timer.cpp
    Timestamp.cpp
    InetAddress.cpp
    Buffer.cpp
)

target_link_libraries(echo_server pthread)
