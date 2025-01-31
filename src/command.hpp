#include <shared_mutex>
#include <mutex>
#include <string>
#include <vector>
#include <unordered_map>
#include <functional>
#include <algorithm>

using CommandHandler = std::function<std::string(const std::vector<std::string>&)>;

class CommandDispatcher {
public:
    CommandDispatcher() {
        registerCommand("PING", [](const std::vector<std::string>& args) {
            return std::string("+PONG\r\n");
        });
        
        registerCommand("ECHO", [](const std::vector<std::string>& args) {
            if (args.size() < 2) return std::string("-ERR wrong number of arguments for 'echo' command\r\n");
            return "$" + std::to_string(args[1].length()) + "\r\n" + args[1] + "\r\n";
        });

        registerCommand("SET", [this](const std::vector<std::string>& args) {
            if (args.size() < 3) return std::string("-ERR wrong number of arguments for 'set' command\r\n");
            std::unique_lock<std::shared_mutex> lock(mutex_);
            store_[args[1]] = args[2];
            return std::string("+OK\r\n");
        });

        registerCommand("GET", [this](const std::vector<std::string>& args) {
            if (args.size() < 2) return std::string("-ERR wrong number of arguments for 'get' command\r\n");
            std::shared_lock<std::shared_mutex> lock(mutex_);
            if (store_.find(args[1]) == store_.end()) {
                return std::string("$-1\r\n");
            }
            return "$" + std::to_string(store_[args[1]].length()) + "\r\n" + store_[args[1]] + "\r\n";
        });

        registerCommand("DEL", [this](const std::vector<std::string>& args) {
            if (args.size() < 2) return std::string("-ERR wrong number of arguments for 'del' command\r\n");
            std::unique_lock<std::shared_mutex> lock(mutex_);
            int count = 0;
            for (size_t i = 1; i < args.size(); ++i) {
                if (store_.erase(args[i])) {
                    count++;
                }
            }
            return ":" + std::to_string(count) + "\r\n";
        });

        registerCommand("INFO", [](const std::vector<std::string>& args) {
            std::string info = "# Server\r\n"
                               "redis_version:0.0.1\r\n"
                               "redis_mode:standalone\r\n"
                               "os:Windows\r\n"
                               "arch_bits:64\r\n"
                               "multiplexing_api:poll\r\n"
                               "process_id:1\r\n"
                               "tcp_port:6379\r\n"
                               "\r\n"
                               "# Clients\r\n"
                               "connected_clients:1\r\n"
                               "\r\n"
                               "# Memory\r\n"
                               "used_memory:1024\r\n";
            return "$" + std::to_string(info.length()) + "\r\n" + info + "\r\n";
        });
    }

    void registerCommand(const std::string& name, CommandHandler handler) {
        std::string upper_name = name;
        std::transform(upper_name.begin(), upper_name.end(), upper_name.begin(), ::toupper);
        handlers_[upper_name] = handler;
    }

    std::string dispatch(const std::vector<std::string>& args) {
        if (args.empty()) return "-ERR empty command\r\n";

        std::string cmd_name = args[0];
        std::transform(cmd_name.begin(), cmd_name.end(), cmd_name.begin(), ::toupper);

        if (handlers_.find(cmd_name) != handlers_.end()) {
            return handlers_[cmd_name](args);
        }

        return "-ERR unknown command '" + cmd_name + "'\r\n";
    }

private:
    std::unordered_map<std::string, CommandHandler> handlers_;
    std::unordered_map<std::string, std::string> store_;
    mutable std::shared_mutex mutex_;
};
