#pragma once

#include <cstddef>
#include <string>
#include <vector>

struct BSTNode
{
    int key = 0;
    BSTNode* left = nullptr;
    BSTNode* right = nullptr;
    BSTNode* parent = nullptr;

    explicit BSTNode(int value);
};

class BST
{
public:
    BST() = default;
    ~BST();

    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;

    bool insert(int key);
    bool remove(int key);
    BSTNode* search(int key) const;

    BSTNode* minimum(BSTNode* node) const;
    BSTNode* maximum(BSTNode* node) const;
    BSTNode* successor(BSTNode* node) const;
    BSTNode* predecessor(BSTNode* node) const;
    BSTNode* successorByKey(int key) const;
    BSTNode* predecessorByKey(int key) const;

    void inorderWalk(std::vector<int>& out) const;
    void rangeSearch(int low, int high, std::vector<int>& out,
                     std::vector<int>& visited) const;

    std::string toAscii() const;
    std::size_t height() const;
    std::size_t size() const;
    BSTNode* rootNode() const;

    std::size_t lastVisited() const;
    void resetVisited();

private:
    BSTNode* root = nullptr;
    std::size_t nodeCount = 0;
    mutable std::size_t visitedCount = 0;

    BSTNode* searchNode(int key) const;
    void transplant(BSTNode* u, BSTNode* v);
    void clear(BSTNode* node);
    void inorder(BSTNode* node, std::vector<int>& out) const;
    void range(BSTNode* node, int low, int high, std::vector<int>& out,
               std::vector<int>& visited) const;
    std::size_t heightNode(BSTNode* node) const;
    void buildLines(BSTNode* node, int depth, std::vector<std::string>& lines) const;
};
