#include "bpt.h"
#include <cstring>
#include <functional>

const int MAX_KEYS = 100; // Adjust based on performance
const int NODE_SIZE = 4096; // Page size

BPTNode::BPTNode(bool leaf) : is_leaf(leaf), num_keys(0), next_leaf(-1), parent(-1) {
    keys.resize(MAX_KEYS);
    if (is_leaf) {
        values.resize(MAX_KEYS);
    } else {
        children.resize(MAX_KEYS + 1, -1);
    }
}

void BPTNode::serialize(std::fstream &file) {
    file.write(reinterpret_cast<char*>(&is_leaf), sizeof(bool));
    file.write(reinterpret_cast<char*>(&num_keys), sizeof(int));
    file.write(reinterpret_cast<char*>(&next_leaf), sizeof(int));
    file.write(reinterpret_cast<char*>(&parent), sizeof(int));

    for (int i = 0; i < num_keys; i++) {
        int key_len = keys[i].length();
        file.write(reinterpret_cast<char*>(&key_len), sizeof(int));
        file.write(keys[i].c_str(), key_len);
    }

    if (is_leaf) {
        for (int i = 0; i < num_keys; i++) {
            file.write(reinterpret_cast<char*>(&values[i]), sizeof(int));
        }
    } else {
        for (int i = 0; i <= num_keys; i++) {
            file.write(reinterpret_cast<char*>(&children[i]), sizeof(int));
        }
    }
}

void BPTNode::deserialize(std::fstream &file) {
    file.read(reinterpret_cast<char*>(&is_leaf), sizeof(bool));
    file.read(reinterpret_cast<char*>(&num_keys), sizeof(int));
    file.read(reinterpret_cast<char*>(&next_leaf), sizeof(int));
    file.read(reinterpret_cast<char*>(&parent), sizeof(int));

    keys.resize(MAX_KEYS);
    if (is_leaf) {
        values.resize(MAX_KEYS);
    } else {
        children.resize(MAX_KEYS + 1, -1);
    }

    for (int i = 0; i < num_keys; i++) {
        int key_len;
        file.read(reinterpret_cast<char*>(&key_len), sizeof(int));
        char* key_buf = new char[key_len + 1];
        file.read(key_buf, key_len);
        key_buf[key_len] = '\0';
        keys[i] = std::string(key_buf);
        delete[] key_buf;
    }

    if (is_leaf) {
        for (int i = 0; i < num_keys; i++) {
            file.read(reinterpret_cast<char*>(&values[i]), sizeof(int));
        }
    } else {
        for (int i = 0; i <= num_keys; i++) {
            file.read(reinterpret_cast<char*>(&children[i]), sizeof(int));
        }
    }
}

BPlusTree::BPlusTree(const std::string &fname) : filename(fname), root_offset(-1), next_free_offset(0) {
    initialize_file();
}

BPlusTree::~BPlusTree() {
    if (file.is_open()) {
        file.close();
    }
}

void BPlusTree::initialize_file() {
    file.open(filename, std::ios::in | std::ios::out | std::ios::binary);

    if (!file.is_open()) {
        // File doesn't exist, create it
        file.open(filename, std::ios::out | std::ios::binary);
        file.close();
        file.open(filename, std::ios::in | std::ios::out | std::ios::binary);

        // Write header
        file.seekp(0);
        file.write(reinterpret_cast<char*>(&root_offset), sizeof(int));
        file.write(reinterpret_cast<char*>(&next_free_offset), sizeof(int));

        // Create initial root node (leaf)
        BPTNode root(true);
        root_offset = allocate_node();
        write_node(root_offset, root);

        // Update header
        file.seekp(0);
        file.write(reinterpret_cast<char*>(&root_offset), sizeof(int));
        file.write(reinterpret_cast<char*>(&next_free_offset), sizeof(int));
    } else {
        // Read existing header
        file.seekg(0);
        file.read(reinterpret_cast<char*>(&root_offset), sizeof(int));
        file.read(reinterpret_cast<char*>(&next_free_offset), sizeof(int));
    }
}

int BPlusTree::allocate_node() {
    int offset = next_free_offset;
    next_free_offset += NODE_SIZE;
    return offset;
}

void BPlusTree::write_node(int offset, BPTNode &node) {
    file.seekp(offset);
    node.serialize(file);
    file.flush();
}

void BPlusTree::read_node(int offset, BPTNode &node) {
    file.seekg(offset);
    node.deserialize(file);
}

int BPlusTree::find_leaf(const std::string &key) {
    if (root_offset == -1) return -1;

    int current_offset = root_offset;
    BPTNode current_node;

    while (true) {
        read_node(current_offset, current_node);

        if (current_node.is_leaf) {
            return current_offset;
        }

        // Find the appropriate child
        int i = 0;
        while (i < current_node.num_keys && key > current_node.keys[i]) {
            i++;
        }

        current_offset = current_node.children[i];
    }
}

void BPlusTree::insert(const std::string &key, int value) {
    int leaf_offset = find_leaf(key);
    if (leaf_offset == -1) return;

    BPTNode leaf;
    read_node(leaf_offset, leaf);

    // Check if key-value pair already exists
    for (int i = 0; i < leaf.num_keys; i++) {
        if (leaf.keys[i] == key && leaf.values[i] == value) {
            return; // Already exists
        }
    }

    insert_in_leaf(leaf_offset, key, value);
}

void BPlusTree::insert_in_leaf(int leaf_offset, const std::string &key, int value) {
    BPTNode leaf;
    read_node(leaf_offset, leaf);

    // Find position to insert
    int pos = 0;
    while (pos < leaf.num_keys && leaf.keys[pos] < key) {
        pos++;
    }

    // Also check for value ordering if keys are equal
    while (pos < leaf.num_keys && leaf.keys[pos] == key && leaf.values[pos] < value) {
        pos++;
    }

    // Shift elements to make space
    for (int i = leaf.num_keys; i > pos; i--) {
        leaf.keys[i] = leaf.keys[i-1];
        leaf.values[i] = leaf.values[i-1];
    }

    leaf.keys[pos] = key;
    leaf.values[pos] = value;
    leaf.num_keys++;

    write_node(leaf_offset, leaf);

    // Check if we need to split
    if (leaf.num_keys == MAX_KEYS) {
        split_leaf(leaf_offset);
    }
}

void BPlusTree::split_leaf(int leaf_offset) {
    BPTNode leaf;
    read_node(leaf_offset, leaf);

    int new_leaf_offset = allocate_node();
    BPTNode new_leaf(true);

    int split_point = MAX_KEYS / 2;

    // Copy second half to new leaf
    for (int i = split_point; i < MAX_KEYS; i++) {
        new_leaf.keys[i - split_point] = leaf.keys[i];
        new_leaf.values[i - split_point] = leaf.values[i];
    }

    new_leaf.num_keys = MAX_KEYS - split_point;
    leaf.num_keys = split_point;

    // Update linked list
    new_leaf.next_leaf = leaf.next_leaf;
    leaf.next_leaf = new_leaf_offset;
    new_leaf.parent = leaf.parent;

    write_node(leaf_offset, leaf);
    write_node(new_leaf_offset, new_leaf);

    // Insert new key into parent
    insert_in_parent(leaf_offset, new_leaf.keys[0], new_leaf_offset);
}

void BPlusTree::insert_in_parent(int n_offset, const std::string &key, int n_prime_offset) {
    BPTNode n;
    read_node(n_offset, n);

    if (n.parent == -1) {
        // Create new root
        int new_root_offset = allocate_node();
        BPTNode new_root(false);

        new_root.keys[0] = key;
        new_root.children[0] = n_offset;
        new_root.children[1] = n_prime_offset;
        new_root.num_keys = 1;

        n.parent = new_root_offset;
        BPTNode n_prime;
        read_node(n_prime_offset, n_prime);
        n_prime.parent = new_root_offset;

        write_node(n_offset, n);
        write_node(n_prime_offset, n_prime);
        write_node(new_root_offset, new_root);

        root_offset = new_root_offset;

        // Update header
        file.seekp(0);
        file.write(reinterpret_cast<char*>(&root_offset), sizeof(int));
        file.write(reinterpret_cast<char*>(&next_free_offset), sizeof(int));

        return;
    }

    int parent_offset = n.parent;
    BPTNode parent;
    read_node(parent_offset, parent);

    // Find position to insert
    int pos = 0;
    while (pos < parent.num_keys && parent.keys[pos] < key) {
        pos++;
    }

    // Shift elements
    for (int i = parent.num_keys; i > pos; i--) {
        parent.keys[i] = parent.keys[i-1];
        parent.children[i+1] = parent.children[i];
    }

    parent.keys[pos] = key;
    parent.children[pos+1] = n_prime_offset;
    parent.num_keys++;

    write_node(parent_offset, parent);

    // Update n_prime's parent
    BPTNode n_prime;
    read_node(n_prime_offset, n_prime);
    n_prime.parent = parent_offset;
    write_node(n_prime_offset, n_prime);

    // Check if parent needs splitting
    if (parent.num_keys == MAX_KEYS) {
        split_internal(parent_offset);
    }
}

void BPlusTree::split_internal(int node_offset) {
    BPTNode node;
    read_node(node_offset, node);

    int new_node_offset = allocate_node();
    BPTNode new_node(false);

    int split_point = MAX_KEYS / 2;
    std::string promote_key = node.keys[split_point];

    // Copy second half to new node
    for (int i = split_point + 1; i < MAX_KEYS; i++) {
        new_node.keys[i - split_point - 1] = node.keys[i];
        new_node.children[i - split_point - 1] = node.children[i];

        // Update children's parent
        BPTNode child;
        read_node(node.children[i], child);
        child.parent = new_node_offset;
        write_node(node.children[i], child);
    }
    new_node.children[MAX_KEYS - split_point - 1] = node.children[MAX_KEYS];

    // Update last child's parent
    BPTNode last_child;
    read_node(node.children[MAX_KEYS], last_child);
    last_child.parent = new_node_offset;
    write_node(node.children[MAX_KEYS], last_child);

    new_node.num_keys = MAX_KEYS - split_point - 1;
    node.num_keys = split_point;

    new_node.parent = node.parent;

    write_node(node_offset, node);
    write_node(new_node_offset, new_node);

    // Insert into parent
    insert_in_parent(node_offset, promote_key, new_node_offset);
}

void BPlusTree::remove(const std::string &key, int value) {
    int leaf_offset = find_leaf(key);
    if (leaf_offset == -1) return;

    delete_from_leaf(leaf_offset, key, value);
}

void BPlusTree::delete_from_leaf(int leaf_offset, const std::string &key, int value) {
    BPTNode leaf;
    read_node(leaf_offset, leaf);

    // Find the exact key-value pair
    int pos = -1;
    for (int i = 0; i < leaf.num_keys; i++) {
        if (leaf.keys[i] == key && leaf.values[i] == value) {
            pos = i;
            break;
        }
    }

    if (pos == -1) return; // Not found

    // Shift elements to remove
    for (int i = pos; i < leaf.num_keys - 1; i++) {
        leaf.keys[i] = leaf.keys[i+1];
        leaf.values[i] = leaf.values[i+1];
    }

    leaf.num_keys--;
    write_node(leaf_offset, leaf);

    // Note: For simplicity, we're not implementing redistribution/merging
    // This might cause some performance issues but should work for basic functionality
}

std::vector<int> BPlusTree::find(const std::string &key) {
    std::vector<int> results;

    int leaf_offset = find_leaf(key);
    if (leaf_offset == -1) return results;

    BPTNode leaf;
    read_node(leaf_offset, leaf);

    // Find all matching values in this leaf
    for (int i = 0; i < leaf.num_keys; i++) {
        if (leaf.keys[i] == key) {
            results.push_back(leaf.values[i]);
        }
    }

    // Sort the results (they should already be sorted due to insertion order)
    std::sort(results.begin(), results.end());

    return results;
}