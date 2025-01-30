cmake_minimum_required(VERSION 3.10)
project(redis-cpp)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(redis-server src/server.cpp)

if(WIN32)
    target_link_libraries(redis-server ws2_32)
endif()

add_executable(benchmark src/benchmark.cpp)
if(WIN32)
    target_link_libraries(benchmark ws2_32)
endif()

add_executable(redis-client src/client.cpp)
if(WIN32)
    target_link_libraries(redis-client ws2_32)
endif()
