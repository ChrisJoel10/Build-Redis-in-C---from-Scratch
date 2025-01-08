cmake_minimum_required(VERSION 3.10)
project(redis-cpp)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(redis-server src/server.cpp)
