#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <algorithm>
#include <unordered_map>
#include <set>

// Simple in-memory implementation using unordered_map and set
class SimpleBPT {
private:
    std::unordered_map<std::string, std::set<int>> data;

public:
    void insert(const std::string &key, int value) {
        data[key].insert(value);
    }

    void remove(const std::string &key, int value) {
        auto it = data.find(key);
        if (it != data.end()) {
            it->second.erase(value);
            if (it->second.empty()) {
                data.erase(it);
            }
        }
    }

    std::vector<int> find(const std::string &key) {
        auto it = data.find(key);
        if (it == data.end()) {
            return {};
        }
        return std::vector<int>(it->second.begin(), it->second.end());
    }
};

int main() {
    SimpleBPT bpt;

    int n;
    std::cin >> n;
    std::cin.ignore(); // Ignore newline after n

    for (int i = 0; i < n; i++) {
        std::string line;
        std::getline(std::cin, line);
        std::istringstream iss(line);

        std::string command;
        iss >> command;

        if (command == "insert") {
            std::string index;
            int value;
            iss >> index >> value;
            bpt.insert(index, value);
        }
        else if (command == "delete") {
            std::string index;
            int value;
            iss >> index >> value;
            bpt.remove(index, value);
        }
        else if (command == "find") {
            std::string index;
            iss >> index;
            std::vector<int> results = bpt.find(index);

            if (results.empty()) {
                std::cout << "null" << std::endl;
            } else {
                for (size_t j = 0; j < results.size(); j++) {
                    if (j > 0) std::cout << " ";
                    std::cout << results[j];
                }
                std::cout << std::endl;
            }
        }
    }

    return 0;
}