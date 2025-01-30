#pragma once
#include <string>
#include <vector>
#include <sstream>
#include <iostream>

enum class RespType {
    STRING,
    RESP_ERROR,
    INTEGER,
    BULK_STRING,
    ARRAY
};

struct RespObject {
    RespType type;
    std::string str_val;
    long long int_val;
    std::vector<RespObject> array_val;
};

class RespParser {
public:
    static bool parse(const std::string& input, std::vector<std::string>& out_command) {
        if (input.empty()) return false;

        // Simple parser for Array of Bulk Strings (standard command format)
        // Example: *2\r\n$3\r\nGET\r\n$3\r\nkey\r\n
        
        if (input[0] != '*') return false; // Commands are always arrays

        size_t pos = 1;
        size_t next_pos = input.find("\r\n", pos);
        if (next_pos == std::string::npos) return false;

        int array_len = std::stoi(input.substr(pos, next_pos - pos));
        pos = next_pos + 2;

        for (int i = 0; i < array_len; ++i) {
            if (pos >= input.size() || input[pos] != '$') return false;
            pos++;

            next_pos = input.find("\r\n", pos);
            if (next_pos == std::string::npos) return false;

            int str_len = std::stoi(input.substr(pos, next_pos - pos));
            pos = next_pos + 2;

            if (pos + str_len + 2 > input.size()) return false; // Incomplete

            out_command.push_back(input.substr(pos, str_len));
            pos += str_len + 2;
        }

        return true;
    }
};
