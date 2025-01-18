#include <iostream>
#include <string>
#include <vector>
#include <algorithm>
#include <fcntl.h>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#define poll WSAPoll
#else
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <poll.h>
#endif

const int PORT = 6379;

void set_nonblocking(int fd) {
#ifdef _WIN32
    u_long mode = 1;
    ioctlsocket(fd, FIONBIO, &mode);
#else
    int flags = fcntl(fd, F_GETFL, 0);
    fcntl(fd, F_SETFL, flags | O_NONBLOCK);
#endif
}

int main() {
    std::cout << "Redis-cpp server starting on port " << PORT << "..." << std::endl;

#ifdef _WIN32
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup failed" << std::endl;
        return 1;
    }
#endif

    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        std::cerr << "Failed to create socket" << std::endl;
        return 1;
    }

    int opt = 1;
#ifdef _WIN32
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));
#else
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
#endif

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);

    if (bind(server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        std::cerr << "Bind failed" << std::endl;
        return 1;
    }

    if (listen(server_fd, 5) < 0) {
        std::cerr << "Listen failed" << std::endl;
        return 1;
    }

    set_nonblocking(server_fd);

    std::vector<struct pollfd> fds;
    fds.push_back({(SOCKET)server_fd, POLLIN, 0});

    std::cout << "Waiting for connections..." << std::endl;

    while (true) {
        int ret = poll(fds.data(), (ULONG)fds.size(), -1);
        if (ret < 0) {
            std::cerr << "Poll failed" << std::endl;
            break;
        }

        for (size_t i = 0; i < fds.size(); ++i) {
            if (fds[i].revents & POLLIN) {
                if (fds[i].fd == server_fd) {
                    // New connection
                    sockaddr_in client_addr{};
#ifdef _WIN32
                    int client_len = sizeof(client_addr);
#else
                    socklen_t client_len = sizeof(client_addr);
#endif
                    int client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &client_len);
                    if (client_fd >= 0) {
                        set_nonblocking(client_fd);
                        fds.push_back({(SOCKET)client_fd, POLLIN, 0});
                        std::cout << "Client connected! FD: " << client_fd << std::endl;
                    }
#include "protocol.hpp"
#include "command.hpp"

// ... (previous includes)

// Global dispatcher for now
CommandDispatcher dispatcher;

// ... (inside main loop)

                        std::vector<std::string> command;
                        if (RespParser::parse(buffer, command)) {
                            std::cout << "Parsed command: " << command[0] << std::endl;
                            
                            std::string response = dispatcher.dispatch(command);
                            send(fds[i].fd, response.c_str(), response.length(), 0);
                        } else {
                            std::cerr << "Failed to parse command" << std::endl;
                        }


            }
        }
    }

#ifdef _WIN32
    closesocket(server_fd);
    WSACleanup();
#else
    close(server_fd);
#endif

    return 0;
}
