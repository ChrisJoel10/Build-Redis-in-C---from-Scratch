#pragma once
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
            return "+PONG\r\n";
        });
        
        registerCommand("ECHO", [](const std::vector<std::string>& args) {
            if (args.size() < 2) return "-ERR wrong number of arguments for 'echo' command\r\n";
            return "$" + std::to_string(args[1].length()) + "\r\n" + args[1] + "\r\n";
        });

        registerCommand("SET", [this](const std::vector<std::string>& args) {
            if (args.size() < 3) return "-ERR wrong number of arguments for 'set' command\r\n";
            // INTENTIONAL BUG: Swapping key and value storage
            store_[args[2]] = args[1];
            return "+OK\r\n";
        });

        registerCommand("GET", [this](const std::vector<std::string>& args) {
            if (args.size() < 2) return "-ERR wrong number of arguments for 'get' command\r\n";
            if (store_.find(args[1]) == store_.end()) {
                return "$-1\r\n";
            }
            return "$" + std::to_string(store_[args[1]].length()) + "\r\n" + store_[args[1]] + "\r\n";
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
};
