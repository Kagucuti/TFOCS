#pragma once

#include "common/Statistics.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

class BPlusTree
{
public:
    using Key = std::int32_t;
    using Value = std::int64_t;

    struct Config
    {
        std::size_t leafMaxKeys = 204;      // 204 pairs key-data
        std::size_t internalMaxKeys = 2047; // 2047 keys, 2048 children
    };

    explicit BPlusTree(Config config = Config());
    ~BPlusTree();

    BPlusTree(const BPlusTree&) = delete;
    BPlusTree& operator=(const BPlusTree&) = delete;

    bool search(Key key, Value& outValue) const;
    void insert(Key key, Value value);
    bool remove(Key key);

    std::size_t height() const; // number of levels, root alone = 1
    std::size_t size() const;

    void resetCounters() const;
    Counters counters() const;

    std::string toString() const;
    std::vector<Key> keysInOrder() const;

    static Config manualConfig();      // m=6
    static Config benchmarkConfig();   // leaf 204, internal 2047

private:
    struct Node
    {
        bool leaf = false;
        std::vector<Key> keys;
        explicit Node(bool isLeaf);
        virtual ~Node() = default;
    };

    struct InternalNode : Node
    {
        std::vector<Node*> children; // size = keys.size() + 1
        InternalNode();
    };

    struct LeafNode : Node
    {
        std::vector<Value> values;
        LeafNode* next = nullptr;
        LeafNode();
    };

    Config cfg;
    Node* root = nullptr;
    std::size_t itemCount = 0;
    mutable Counters stats;

    std::size_t leafMinKeys() const;
    std::size_t internalMinKeys() const;
    std::size_t internalMaxChildren() const;

    LeafNode* findLeaf(Key key, std::vector<Node*>* path = nullptr) const;
    std::size_t childIndexForKey(const InternalNode* node, Key key) const;

    void splitLeaf(LeafNode* leaf, std::vector<Node*>& path);
    void splitInternal(InternalNode* node, std::vector<Node*>& path);
    void insertIntoParent(std::vector<Node*>& path, Node* left, Key splitKey, Node* right);

    void eraseFromLeaf(LeafNode* leaf, std::size_t index);
    void rebalanceLeaf(std::vector<Node*>& path);
    void rebalanceInternal(std::vector<Node*>& path);

    void borrowLeafFromLeft(LeafNode* leaf, LeafNode* left, InternalNode* parent, std::size_t sepIndex);
    void borrowLeafFromRight(LeafNode* leaf, LeafNode* right, InternalNode* parent, std::size_t sepIndex);
    void mergeLeafWithRight(LeafNode* leaf, LeafNode* right, InternalNode* parent, std::size_t sepIndex);

    void borrowInternalFromLeft(InternalNode* node, InternalNode* left, InternalNode* parent, std::size_t sepIndex);
    void borrowInternalFromRight(InternalNode* node, InternalNode* right, InternalNode* parent, std::size_t sepIndex);
    void mergeInternalWithRight(InternalNode* node, InternalNode* right, InternalNode* parent, std::size_t sepIndex);

    void clear(Node* node);
    void toStringNode(const Node* node, std::string& out, int depth) const;
    void collectLeafKeys(const Node* node, std::vector<Key>& out) const;

    void noteRead(const Node* node) const;
    void noteWrite(const Node* node) const;
};
