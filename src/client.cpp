#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")
#else
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#endif

const int PORT = 6379;

int main() {
#ifdef _WIN32
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        std::cerr << "Socket creation failed" << std::endl;
        return 1;
    }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr);

    if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        std::cerr << "Connection failed. Is the server running?" << std::endl;
        return 1;
    }

    std::cout << "Connected to Redis-cpp server!" << std::endl;
    std::cout << "Type commands (e.g., SET key value, GET key). Type 'exit' to quit." << std::endl;

    std::string line;
    while (true) {
        std::cout << "> ";
        if (!std::getline(std::cin, line) || line == "exit") break;
        if (line.empty()) continue;

        // Simple parsing to RESP array
        // We split by space and construct RESP
        // This is a very basic parser and won't handle quotes properly, but good enough for simple testing
        std::vector<std::string> args;
        std::string current;
        for (char c : line) {
            if (c == ' ') {
                if (!current.empty()) {
                    args.push_back(current);
                    current.clear();
                }
            } else {
                current += c;
            }
        }
        if (!current.empty()) args.push_back(current);

        std::string resp = "*" + std::to_string(args.size()) + "\r\n";
        for (const auto& arg : args) {
            resp += "$" + std::to_string(arg.length()) + "\r\n" + arg + "\r\n";
        }

        send(sock, resp.c_str(), resp.length(), 0);

        char buffer[4096];
        int n = recv(sock, buffer, sizeof(buffer) - 1, 0);
        if (n > 0) {
            buffer[n] = '\0';
            std::cout << buffer; // Raw RESP output from server
        } else {
            std::cout << "Server disconnected" << std::endl;
            break;
        }
    }

#ifdef _WIN32
    closesocket(sock);
    WSACleanup();
#else
    close(sock);
#endif

    return 0;
}
