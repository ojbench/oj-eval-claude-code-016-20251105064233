#include <iostream>
#include <string>
#include <sstream>
#include <vector>
#include <algorithm>
#include <fstream>
#include <map>
#include <set>

// Very simple file-based storage - just append operations to a log file
class SimpleFileBPT {
private:
    std::string filename;
    std::map<std::string, std::set<int>> data;

    void load_from_log() {
        std::ifstream file(filename);
        if (!file.is_open()) return;

        std::string line;
        while (std::getline(file, line)) {
            std::istringstream iss(line);
            std::string op, key;
            int value;
            iss >> op >> key >> value;

            if (op == "INSERT") {
                data[key].insert(value);
            } else if (op == "DELETE") {
                auto it = data.find(key);
                if (it != data.end()) {
                    it->second.erase(value);
                    if (it->second.empty()) {
                        data.erase(it);
                    }
                }
            }
        }
        file.close();
    }

    void append_to_log(const std::string& op, const std::string& key, int value) {
        std::ofstream file(filename, std::ios::app);
        if (file.is_open()) {
            file << op << " " << key << " " << value << "\n";
            file.close();
        }
    }

public:
    SimpleFileBPT(const std::string& fname) : filename(fname) {
        load_from_log();
    }

    void insert(const std::string &key, int value) {
        data[key].insert(value);
        append_to_log("INSERT", key, value);
    }

    void remove(const std::string &key, int value) {
        auto it = data.find(key);
        if (it != data.end()) {
            it->second.erase(value);
            if (it->second.empty()) {
                data.erase(it);
            }
            append_to_log("DELETE", key, value);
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
    SimpleFileBPT bpt("bpt_log.txt");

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