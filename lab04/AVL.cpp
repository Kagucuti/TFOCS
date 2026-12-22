#include "AVL.h"

#include <algorithm>
#include <cstddef>
#include <sstream>
#include <string>
#include <vector>

using std::size_t;
using std::string;
using std::vector;

AVLNode::AVLNode(int value)
    : key(value)
{
}

AVL::~AVL()
{
    clear(root);
}

int AVL::nodeHeight(AVLNode* node) const
{
    if (node == nullptr)
        return 0;
    return node->height;
}

int AVL::balanceFactor(AVLNode* node) const
{
    if (node == nullptr)
        return 0;
    return nodeHeight(node->left) - nodeHeight(node->right);
}

void AVL::updateHeight(AVLNode* node)
{
    if (node == nullptr)
        return;

    const int leftHeight = nodeHeight(node->left);
    const int rightHeight = nodeHeight(node->right);
    node->height = 1 + (leftHeight > rightHeight ? leftHeight : rightHeight);
}

AVLNode* AVL::rotateLeft(AVLNode* x)
{
    AVLNode* y = x->right;
    AVLNode* t2 = y->left;

    y->left = x;
    y->parent = x->parent;

    x->right = t2;
    if (t2 != nullptr)
        t2->parent = x;

    if (y->parent == nullptr)
        root = y;
    else if (y->parent->left == x)
        y->parent->left = y;
    else
        y->parent->right = y;

    x->parent = y;

    updateHeight(x);
    updateHeight(y);

    ++rotationCount;
    return y;
}

AVLNode* AVL::rotateRight(AVLNode* y)
{
    AVLNode* x = y->left;
    AVLNode* t2 = x->right;

    x->right = y;
    x->parent = y->parent;

    y->left = t2;
    if (t2 != nullptr)
        t2->parent = y;

    if (x->parent == nullptr)
        root = x;
    else if (x->parent->left == y)
        x->parent->left = x;
    else
        x->parent->right = x;

    y->parent = x;

    updateHeight(y);
    updateHeight(x);

    ++rotationCount;
    return x;
}

AVLNode* AVL::rebalance(AVLNode* node)
{
    updateHeight(node);
    const int balance = balanceFactor(node);

    if (balance > 1)
    {
        if (balanceFactor(node->left) < 0)
            rotateLeft(node->left);
        return rotateRight(node);
    }

    if (balance < -1)
    {
        if (balanceFactor(node->right) > 0)
            rotateRight(node->right);
        return rotateLeft(node);
    }

    return node;
}

bool AVL::insert(int key)
{
    AVLNode* parent = nullptr;
    AVLNode* current = root;

    while (current != nullptr)
    {
        visitedCount = 0;
        rotationCount = 0;

        parent = current;
        ++visitedCount;
        if (key == current->key)
            return false;
        if (key < current->key)
            current = current->left;
        else
            current = current->right;
    }

    AVLNode* node = new AVLNode(key);
    node->parent = parent;

    if (parent == nullptr)
        root = node;
    else if (key < parent->key)
        parent->left = node;
    else
        parent->right = node;

    ++nodeCount;

    AVLNode* walk = parent;

    while (walk != nullptr)
    {
        ++visitedCount;

        AVLNode* next = walk->parent;
        rebalance(walk);
        walk = next;
    }

    return true;
}

AVLNode* AVL::search(int key) const
{
    visitedCount = 0;
    return searchNode(key);
}

AVLNode* AVL::searchNode(int key) const
{
    AVLNode* current = root;
    while (current != nullptr)
    {
        ++visitedCount;
        if (key == current->key)
            return current;
        if (key < current->key)
            current = current->left;
        else
            current = current->right;
    }
    return nullptr;
}

AVLNode* AVL::minimum(AVLNode* node) const
{
    while (node != nullptr)
    {
        ++visitedCount;

        if (node->left == nullptr)
            return node;

        node = node->left;
    }

    return nullptr;
}

AVLNode* AVL::maximum(AVLNode* node) const
{
    while (node != nullptr)
    {
        ++visitedCount;

        if (node->right == nullptr)
            return node;

        node = node->right;
    }

    return nullptr;
}

AVLNode* AVL::successor(AVLNode* node) const
{
    if (node == nullptr)
        return nullptr;

    if (node->right != nullptr)
        return minimum(node->right);

    AVLNode* current = node;
    AVLNode* parent = current->parent;
    while (parent != nullptr && current == parent->right)
    {
        ++visitedCount;
        current = parent;
        parent = parent->parent;
    }
    if (parent != nullptr)
        ++visitedCount;
    return parent;
}

AVLNode* AVL::predecessor(AVLNode* node) const
{
    if (node == nullptr)
        return nullptr;

    if (node->left != nullptr)
        return maximum(node->left);

    AVLNode* current = node;
    AVLNode* parent = current->parent;
    while (parent != nullptr && current == parent->left)
    {
        ++visitedCount;
        current = parent;
        parent = parent->parent;
    }
    if (parent != nullptr)
        ++visitedCount;
    return parent;
}

AVLNode* AVL::successorByKey(int key) const
{
    AVLNode* node = search(key);
    if (node == nullptr)
        return nullptr;
    return successor(node);
}

AVLNode* AVL::predecessorByKey(int key) const
{
    AVLNode* node = search(key);
    if (node == nullptr)
        return nullptr;
    return predecessor(node);
}

void AVL::transplant(AVLNode* u, AVLNode* v)
{
    if (u->parent == nullptr)
        root = v;
    else if (u == u->parent->left)
        u->parent->left = v;
    else
        u->parent->right = v;

    if (v != nullptr)
        v->parent = u->parent;
}

void AVL::rebalanceUp(AVLNode* node)
{
    while (node != nullptr)
    {
        ++visitedCount;

        AVLNode* next = node->parent;
        rebalance(node);
        node = next;
    }
}

AVLDeleteResult AVL::remove(int key)
{
    visitedCount = 0;
    rotationCount = 0;

    AVLDeleteResult result;
    rotationCount = 0;

    AVLNode* node = searchNode(key);
    if (node == nullptr)
        return result;

    AVLNode* start = nullptr;

    if (node->left == nullptr)
    {
        start = node->parent;
        transplant(node, node->right);
    }
    else if (node->right == nullptr)
    {
        start = node->parent;
        transplant(node, node->left);
    }
    else
    {
        AVLNode* succ = minimum(node->right);
        if (succ->parent == node)
            start = succ;
        else
        {
            start = succ->parent;
            transplant(succ, succ->right);
            succ->right = node->right;
            succ->right->parent = succ;
        }

        transplant(node, succ);
        succ->left = node->left;
        succ->left->parent = succ;
        updateHeight(succ);
    }

    delete node;
    --nodeCount;
    rebalanceUp(start);

    result.removed = true;
    result.rotations = rotationCount;
    return result;
}

void AVL::inorderWalk(vector<int>& out) const
{
    out.clear();
    out.reserve(nodeCount);
    inorder(root, out);
}

void AVL::inorder(AVLNode* node, vector<int>& out) const
{
    if (node == nullptr)
        return;

    inorder(node->left, out);
    out.push_back(node->key);
    inorder(node->right, out);
}

void AVL::rangeSearch(int low, int high, vector<int>& out,
                      vector<int>& visited) const
{
    visitedCount = 0;

    out.clear();
    visited.clear();
    range(root, low, high, out, visited);
}

void AVL::range(AVLNode* node, int low, int high, vector<int>& out,
                vector<int>& visited) const
{
    if (node == nullptr)
        return;

    visited.push_back(node->key);
    ++visitedCount;

    if (node->key > low)
        range(node->left, low, high, out, visited);

    if (node->key >= low && node->key <= high)
        out.push_back(node->key);

    if (node->key < high)
        range(node->right, low, high, out, visited);
}

size_t AVL::height() const
{
    return static_cast<size_t>(nodeHeight(root));
}

size_t AVL::size() const
{
    return nodeCount;
}

AVLNode* AVL::rootNode() const
{
    return root;
}

size_t AVL::lastVisited() const
{
    return visitedCount;
}

size_t AVL::lastRotations() const
{
    return rotationCount;
}

void AVL::resetCounters()
{
    visitedCount = 0;
    rotationCount = 0;
}

void AVL::buildLines(AVLNode* node, int depth, vector<string>& lines) const
{
    if (node == nullptr)
        return;

    buildLines(node->right, depth + 1, lines);

    std::ostringstream line;
    for (int i = 0; i < depth; ++i)
        line << "    ";
    line << node->key
         << " (h=" << node->height
         << ", bf=" << balanceFactor(node) << ')';
    lines.push_back(line.str());

    buildLines(node->left, depth + 1, lines);
}

string AVL::toAscii() const
{
    if (root == nullptr)
        return "(empty)\n";

    vector<string> lines;
    buildLines(root, 0, lines);

    string result;
    for (const string& line : lines)
    {
        result += line;
        result += '\n';
    }
    return result;
}

void AVL::clear(AVLNode* node)
{
    if (node == nullptr)
        return;

    clear(node->left);
    clear(node->right);
    delete node;
}
