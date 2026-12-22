#include "BST.h"

#include <algorithm>
#include <cstddef>
#include <sstream>
#include <string>
#include <vector>

using std::size_t;
using std::string;
using std::vector;

BSTNode::BSTNode(int value)
    : key(value)
{
}

BST::~BST()
{
    clear(root);
}

bool BST::insert(int key)
{
    visitedCount = 0;

    BSTNode* parent = nullptr;
    BSTNode* current = root;

    while (current != nullptr)
    {
        parent = current;
        ++visitedCount;
        if (key == current->key)
            return false;
        if (key < current->key)
            current = current->left;
        else
            current = current->right;
    }

    BSTNode* node = new BSTNode(key);
    node->parent = parent;

    if (parent == nullptr)
        root = node;
    else if (key < parent->key)
        parent->left = node;
    else
        parent->right = node;

    ++nodeCount;
    return true;
}

BSTNode* BST::search(int key) const
{
    visitedCount = 0;
    return searchNode(key);
}

BSTNode* BST::searchNode(int key) const
{
    BSTNode* current = root;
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

BSTNode* BST::minimum(BSTNode* node) const
{
    if (node == nullptr)
        return nullptr;

    while (node->left != nullptr)
    {
        ++visitedCount;
        node = node->left;
    }

    return node;
}

BSTNode* BST::maximum(BSTNode* node) const
{
    if (node == nullptr)
        return nullptr;

    while (node->right != nullptr)
    {
        ++visitedCount;
        node = node->right;
    }

    return node;
}

BSTNode* BST::successor(BSTNode* node) const
{
    if (node == nullptr)
        return nullptr;
    if (node->right != nullptr)
        return minimum(node->right);

    BSTNode* current = node;
    BSTNode* parent = current->parent;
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

BSTNode* BST::predecessor(BSTNode* node) const
{
    if (node == nullptr)
        return nullptr;
    if (node->left != nullptr)
        return maximum(node->left);

    BSTNode* current = node;
    BSTNode* parent = current->parent;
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

BSTNode* BST::successorByKey(int key) const
{
    BSTNode* node = search(key);
    
    if (node == nullptr)
        return nullptr;

    return successor(node);
}

BSTNode* BST::predecessorByKey(int key) const
{
    BSTNode* node = search(key);
    
    if (node == nullptr)
        return nullptr;

    return predecessor(node);
}

void BST::transplant(BSTNode* u, BSTNode* v)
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

bool BST::remove(int key)
{
    visitedCount = 0;

    BSTNode* node = searchNode(key);
    if (node == nullptr)
        return false;

    if (node->left == nullptr) 
    {
        transplant(node, node->right);
    }    
    else if (node->right == nullptr)
    {
        transplant(node, node->left);
    }
    else
    {
        BSTNode* succ = minimum(node->right);
        if (succ->parent != node)
        {
            transplant(succ, succ->right);
            succ->right = node->right;
            succ->right->parent = succ;
        }
        transplant(node, succ);
        succ->left = node->left;
        succ->left->parent = succ;
    }

    delete node;
    --nodeCount;
    return true;
}

void BST::inorderWalk(vector<int>& out) const
{
    out.clear();
    out.reserve(nodeCount);
    inorder(root, out);
}

void BST::inorder(BSTNode* node, vector<int>& out) const
{
    if (node == nullptr)
        return;

    inorder(node->left, out);
    out.push_back(node->key);
    inorder(node->right, out);
}

void BST::rangeSearch(int low, int high, vector<int>& out,
                      vector<int>& visited) const
{
    visitedCount = 0;

    out.clear();
    visited.clear();
    range(root, low, high, out, visited);
}

void BST::range(BSTNode* node, int low, int high, vector<int>& out,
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

size_t BST::height() const
{
    return heightNode(root);
}

size_t BST::heightNode(BSTNode* node) const
{
    if (node == nullptr)
        return 0;

    const size_t leftHeight = heightNode(node->left);
    const size_t rightHeight = heightNode(node->right);
    return 1 + (leftHeight > rightHeight ? leftHeight : rightHeight);
}

size_t BST::size() const
{
    return nodeCount;
}

BSTNode* BST::rootNode() const
{
    return root;
}

size_t BST::lastVisited() const
{
    return visitedCount;
}

void BST::resetVisited()
{
    visitedCount = 0;
}

void BST::buildLines(BSTNode* node, int depth, vector<string>& lines) const
{
    if (node == nullptr)
        return;

    buildLines(node->right, depth + 1, lines);

    std::ostringstream line;
    for (int i = 0; i < depth; ++i)
        line << "    ";
    line << node->key;
    lines.push_back(line.str());

    buildLines(node->left, depth + 1, lines);
}

string BST::toAscii() const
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

void BST::clear(BSTNode* node)
{
    if (node == nullptr)
        return;

    clear(node->left);
    clear(node->right);
    delete node;
}
