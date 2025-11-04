#ifndef BPT_H
#define BPT_H

#include <string>
#include <vector>
#include <fstream>
#include <iostream>
#include <algorithm>
#include <map>
#include <set>

// B+ Tree node structure
struct BPTNode {
    bool is_leaf;
    int num_keys;
    std::vector<std::string> keys;
    std::vector<int> values; // For leaf nodes
    std::vector<int> children; // For internal nodes (file offsets)
    int next_leaf; // For leaf nodes
    int parent;

    BPTNode(bool leaf = false);
    void serialize(std::fstream &file);
    void deserialize(std::fstream &file);
};

class BPlusTree {
private:
    std::string filename;
    std::fstream file;
    int root_offset;
    int next_free_offset;

    // File management
    void initialize_file();
    int allocate_node();
    void write_node(int offset, BPTNode &node);
    void read_node(int offset, BPTNode &node);

    // Tree operations
    int find_leaf(const std::string &key);
    void insert_in_leaf(int leaf_offset, const std::string &key, int value);
    void insert_in_parent(int n_offset, const std::string &key, int n_prime_offset);
    void split_leaf(int leaf_offset);
    void split_internal(int node_offset);
    void delete_from_leaf(int leaf_offset, const std::string &key, int value);

public:
    BPlusTree(const std::string &fname);
    ~BPlusTree();

    void insert(const std::string &key, int value);
    void remove(const std::string &key, int value);
    std::vector<int> find(const std::string &key);
};

#endif