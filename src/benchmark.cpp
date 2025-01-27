#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <thread>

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
const int NUM_REQUESTS = 10000;

void benchmark(const std::string& label, const std::string& command) {
#ifdef _WIN32
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif

    int sock = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr);

    if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        std::cerr << "Connection failed" << std::endl;
        return;
    }

    auto start = std::chrono::high_resolution_clock::now();

    char buffer[1024];
    for (int i = 0; i < NUM_REQUESTS; ++i) {
        std::string cmd = command + "\r\n"; // Simplified for benchmark
        send(sock, cmd.c_str(), cmd.length(), 0);
        recv(sock, buffer, sizeof(buffer), 0);
    }

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> diff = end - start;

    std::cout << label << ": " << NUM_REQUESTS << " requests in " << diff.count() << "s, "
              << (NUM_REQUESTS / diff.count()) << " req/s" << std::endl;

#ifdef _WIN32
    closesocket(sock);
    WSACleanup();
#else
    close(sock);
#endif
}

int main() {
    std::cout << "Starting benchmark..." << std::endl;
    
    // Note: This benchmark sends raw strings, assuming server handles them or we format as RESP
    // For simplicity in this simulation, we assume the server might accept simple lines or we construct RESP manually.
    // Let's construct a simple RESP array for SET
    std::string set_cmd = "*3\r\n$3\r\nSET\r\n$3\r\nkey\r\n$5\r\nvalue\r\n";
    benchmark("SET", set_cmd);

    std::string get_cmd = "*2\r\n$3\r\nGET\r\n$3\r\nkey\r\n";
    benchmark("GET", get_cmd);

    return 0;
}
