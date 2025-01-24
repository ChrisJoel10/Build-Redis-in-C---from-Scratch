#include <shared_mutex>
#include <mutex>

// ... (previous includes)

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
            std::unique_lock<std::shared_mutex> lock(mutex_);
            store_[args[1]] = args[2];
            return "+OK\r\n";
        });

        registerCommand("GET", [this](const std::vector<std::string>& args) {
            if (args.size() < 2) return "-ERR wrong number of arguments for 'get' command\r\n";
            std::shared_lock<std::shared_mutex> lock(mutex_);
            if (store_.find(args[1]) == store_.end()) {
                return "$-1\r\n";
            }
            return "$" + std::to_string(store_[args[1]].length()) + "\r\n" + store_[args[1]] + "\r\n";
        });

        registerCommand("DEL", [this](const std::vector<std::string>& args) {
            if (args.size() < 2) return "-ERR wrong number of arguments for 'del' command\r\n";
            std::unique_lock<std::shared_mutex> lock(mutex_);
            int count = 0;
            for (size_t i = 1; i < args.size(); ++i) {
                if (store_.erase(args[i])) {
                    count++;
                }
            }
            return ":" + std::to_string(count) + "\r\n";
        });
    }

    // ... (registerCommand and dispatch methods remain same)

private:
    std::unordered_map<std::string, CommandHandler> handlers_;
    std::unordered_map<std::string, std::string> store_;
    mutable std::shared_mutex mutex_;
};
