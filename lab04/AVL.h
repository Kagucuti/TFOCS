#pragma once

#include <cstddef>
#include <string>
#include <vector>

struct AVLNode
{
    int key = 0;
    int height = 1;
    AVLNode* left = nullptr;
    AVLNode* right = nullptr;
    AVLNode* parent = nullptr;

    explicit AVLNode(int value);
};

struct AVLDeleteResult
{
    bool removed = false;
    std::size_t rotations = 0;
};

class AVL
{
public:
    AVL() = default;
    ~AVL();

    AVL(const AVL&) = delete;
    AVL& operator=(const AVL&) = delete;

    bool insert(int key);
    AVLDeleteResult remove(int key);
    AVLNode* search(int key) const;

    AVLNode* minimum(AVLNode* node) const;
    AVLNode* maximum(AVLNode* node) const;
    AVLNode* successor(AVLNode* node) const;
    AVLNode* predecessor(AVLNode* node) const;
    AVLNode* successorByKey(int key) const;
    AVLNode* predecessorByKey(int key) const;

    void inorderWalk(std::vector<int>& out) const;
    void rangeSearch(int low, int high, std::vector<int>& out,
                     std::vector<int>& visited) const;

    std::string toAscii() const;
    std::size_t height() const;
    std::size_t size() const;
    AVLNode* rootNode() const;

    std::size_t lastVisited() const;
    std::size_t lastRotations() const;
    void resetCounters();

private:
    AVLNode* root = nullptr;
    std::size_t nodeCount = 0;
    mutable std::size_t visitedCount = 0;
    mutable std::size_t rotationCount = 0;

    AVLNode* searchNode(int key) const;

    int nodeHeight(AVLNode* node) const;
    int balanceFactor(AVLNode* node) const;
    void updateHeight(AVLNode* node);

    AVLNode* rotateLeft(AVLNode* x);
    AVLNode* rotateRight(AVLNode* y);
    AVLNode* rebalance(AVLNode* node);

    void transplant(AVLNode* u, AVLNode* v);
    void rebalanceUp(AVLNode* node);
    void clear(AVLNode* node);

    void inorder(AVLNode* node, std::vector<int>& out) const;
    void range(AVLNode* node, int low, int high, std::vector<int>& out,
               std::vector<int>& visited) const;

    void buildLines(AVLNode* node, int depth, std::vector<std::string>& lines) const;
};
