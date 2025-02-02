#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <functional>
#include <algorithm>
#include <shared_mutex>
#include <mutex>
#include <fstream>
#include <chrono>

using CommandHandler = std::function<std::string(const std::vector<std::string>&)>;

class CommandDispatcher {
public:
    CommandDispatcher() {
        loadFromDisk();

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
            expirations_.erase(args[1]); // Clear any existing expiration
            return std::string("+OK\r\n");
        });

        registerCommand("GET", [this](const std::vector<std::string>& args) {
            if (args.size() < 2) return std::string("-ERR wrong number of arguments for 'get' command\r\n");
            std::unique_lock<std::shared_mutex> lock(mutex_); // Upgrade to unique lock for potential deletion
            
            if (store_.find(args[1]) == store_.end()) {
                return std::string("$-1\r\n");
            }

            // Check expiration
            if (expirations_.find(args[1]) != expirations_.end()) {
                if (std::chrono::steady_clock::now() > expirations_[args[1]]) {
                    store_.erase(args[1]);
                    expirations_.erase(args[1]);
                    return std::string("$-1\r\n");
                }
            }

            return "$" + std::to_string(store_[args[1]].length()) + "\r\n" + store_[args[1]] + "\r\n";
        });

        registerCommand("DEL", [this](const std::vector<std::string>& args) {
            if (args.size() < 2) return std::string("-ERR wrong number of arguments for 'del' command\r\n");
            std::unique_lock<std::shared_mutex> lock(mutex_);
            int count = 0;
            for (size_t i = 1; i < args.size(); ++i) {
                if (store_.erase(args[i])) {
                    expirations_.erase(args[i]);
                    count++;
                }
            }
            return ":" + std::to_string(count) + "\r\n";
        });

        registerCommand("EXPIRE", [this](const std::vector<std::string>& args) {
            if (args.size() < 3) return std::string("-ERR wrong number of arguments for 'expire' command\r\n");
            std::unique_lock<std::shared_mutex> lock(mutex_);
            if (store_.find(args[1]) == store_.end()) {
                return std::string(":0\r\n");
            }
            try {
                int seconds = std::stoi(args[2]);
                expirations_[args[1]] = std::chrono::steady_clock::now() + std::chrono::seconds(seconds);
                return std::string(":1\r\n");
            } catch (...) {
                return std::string("-ERR value is not an integer or out of range\r\n");
            }
        });

        registerCommand("TTL", [this](const std::vector<std::string>& args) {
            if (args.size() < 2) return std::string("-ERR wrong number of arguments for 'ttl' command\r\n");
            std::shared_lock<std::shared_mutex> lock(mutex_);
            if (store_.find(args[1]) == store_.end()) {
                return std::string(":-2\r\n"); // Key does not exist
            }
            if (expirations_.find(args[1]) == expirations_.end()) {
                return std::string(":-1\r\n"); // Key exists but has no associated expire
            }
            
            auto now = std::chrono::steady_clock::now();
            if (now > expirations_[args[1]]) {
                return std::string(":-2\r\n"); // Expired (should be caught by GET, but safe check)
            }

            auto duration = std::chrono::duration_cast<std::chrono::seconds>(expirations_[args[1]] - now);
            return ":" + std::to_string(duration.count()) + "\r\n";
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

        registerCommand("SCAN", [this](const std::vector<std::string>& args) {
            std::shared_lock<std::shared_mutex> lock(mutex_);
            std::string keys_resp = "*" + std::to_string(store_.size()) + "\r\n";
            for (const auto& pair : store_) {
                keys_resp += "$" + std::to_string(pair.first.length()) + "\r\n" + pair.first + "\r\n";
            }
            return "*2\r\n$1\r\n0\r\n" + keys_resp;
        });

        registerCommand("SAVE", [this](const std::vector<std::string>& args) {
            std::shared_lock<std::shared_mutex> lock(mutex_);
            if (saveToDisk()) {
                return std::string("+OK\r\n");
            } else {
                return std::string("-ERR failed to save\r\n");
            }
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
    std::unordered_map<std::string, std::chrono::steady_clock::time_point> expirations_;
    mutable std::shared_mutex mutex_;
    const std::string DB_FILE = "dump.rdb";

    bool saveToDisk() {
        std::ofstream outfile(DB_FILE, std::ios::binary);
        if (!outfile.is_open()) return false;

        for (const auto& pair : store_) {
            size_t key_len = pair.first.length();
            size_t val_len = pair.second.length();
            outfile.write((char*)&key_len, sizeof(key_len));
            outfile.write(pair.first.c_str(), key_len);
            outfile.write((char*)&val_len, sizeof(val_len));
            outfile.write(pair.second.c_str(), val_len);
        }
        outfile.close();
        std::cout << "DB saved to disk: " << store_.size() << " keys." << std::endl;
        return true;
    }

    void loadFromDisk() {
        std::ifstream infile(DB_FILE, std::ios::binary);
        if (!infile.is_open()) return;

        store_.clear();
        expirations_.clear();
        while (infile.peek() != EOF) {
            size_t key_len;
            if (!infile.read((char*)&key_len, sizeof(key_len))) break;
            std::string key(key_len, '\0');
            infile.read(&key[0], key_len);

            size_t val_len;
            if (!infile.read((char*)&val_len, sizeof(val_len))) break;
            std::string val(val_len, '\0');
            infile.read(&val[0], val_len);

            store_[key] = val;
        }
        infile.close();
        std::cout << "DB loaded from disk: " << store_.size() << " keys." << std::endl;
    }
};
