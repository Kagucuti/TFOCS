#include "bplus_tree/BPlusTree.h"

#include <algorithm>
#include <sstream>

using std::size_t;
using std::string;
using std::vector;

BPlusTree::Node::Node(bool isLeaf) : leaf(isLeaf) {}
BPlusTree::InternalNode::InternalNode() : Node(false) {}
BPlusTree::LeafNode::LeafNode() : Node(true) {}

BPlusTree::BPlusTree(Config config) : cfg(config)
{
    if (cfg.leafMaxKeys < 3)
        cfg.leafMaxKeys = 3;
    if (cfg.internalMaxKeys < 3)
        cfg.internalMaxKeys = 3;
}

BPlusTree::~BPlusTree()
{
    clear(root);
}

BPlusTree::Config BPlusTree::manualConfig()
{
    Config c;
    c.leafMaxKeys = 5;      // m=6, max 5 keys
    c.internalMaxKeys = 5;  // 5 keys, 6 children
    return c;
}

BPlusTree::Config BPlusTree::benchmarkConfig()
{
    Config c;
    c.leafMaxKeys = 204;
    c.internalMaxKeys = 2047;
    return c;
}

size_t BPlusTree::leafMinKeys() const
{
    return (cfg.leafMaxKeys + 1) / 2;
}

size_t BPlusTree::internalMinKeys() const
{
    const size_t m = cfg.internalMaxKeys + 1;
    return (m + 1) / 2 - 1;
}

void BPlusTree::noteRead(const Node* node) const
{
    if (node == nullptr)
        return;
    ++stats.visitedNodes;
    ++stats.diskReads;
}

void BPlusTree::noteWrite(const Node* node) const
{
    if (node == nullptr)
        return;
    ++stats.diskWrites;
}

void BPlusTree::resetCounters() const
{
    stats = Counters{};
}

Counters BPlusTree::counters() const
{
    return stats;
}

size_t BPlusTree::size() const
{
    return itemCount;
}

size_t BPlusTree::height() const
{
    if (root == nullptr)
        return 0;

    size_t h = 1;
    const Node* current = root;
    while (!current->leaf)
    {
        const auto* internal = static_cast<const InternalNode*>(current);
        current = internal->children.front();
        ++h;
    }
    return h;
}

size_t BPlusTree::childIndexForKey(const InternalNode* node, Key key) const
{
    size_t i = 0;
    while (i < node->keys.size() && key >= node->keys[i])
        ++i;
    return i;
}

BPlusTree::LeafNode* BPlusTree::findLeaf(Key key, vector<Node*>* path) const
{
    if (root == nullptr)
        return nullptr;

    Node* current = root;
    if (path != nullptr)
        path->push_back(current);
    noteRead(current);

    while (!current->leaf)
    {
        auto* internal = static_cast<InternalNode*>(current);
        const size_t idx = childIndexForKey(internal, key);
        current = internal->children[idx];
        if (path != nullptr)
            path->push_back(current);
        noteRead(current);
    }

    return static_cast<LeafNode*>(current);
}

bool BPlusTree::search(Key key, Value& outValue) const
{
    LeafNode* leaf = findLeaf(key, nullptr);
    if (leaf == nullptr)
        return false;

    auto it = std::lower_bound(leaf->keys.begin(), leaf->keys.end(), key);
    if (it != leaf->keys.end() && *it == key)
    {
        const size_t index = static_cast<size_t>(it - leaf->keys.begin());
        outValue = leaf->values[index];
        return true;
    }
    return false;
}

void BPlusTree::insert(Key key, Value value)
{
    if (root == nullptr)
    {
        auto* leaf = new LeafNode();
        leaf->keys.push_back(key);
        leaf->values.push_back(value);
        root = leaf;
        ++itemCount;
        noteWrite(leaf);
        return;
    }

    vector<Node*> path;
    LeafNode* leaf = findLeaf(key, &path);

    auto it = std::lower_bound(leaf->keys.begin(), leaf->keys.end(), key);
    if (it != leaf->keys.end() && *it == key)
    {
        const size_t index = static_cast<size_t>(it - leaf->keys.begin());
        leaf->values[index] = value;
        noteWrite(leaf);
        return;
    }

    const size_t index = static_cast<size_t>(it - leaf->keys.begin());
    leaf->keys.insert(leaf->keys.begin() + static_cast<std::ptrdiff_t>(index), key);
    leaf->values.insert(leaf->values.begin() + static_cast<std::ptrdiff_t>(index), value);
    ++itemCount;
    noteWrite(leaf);

    if (leaf->keys.size() > cfg.leafMaxKeys)
        splitLeaf(leaf, path);
}

void BPlusTree::splitLeaf(LeafNode* leaf, vector<Node*>& path)
{
    auto* right = new LeafNode();
    const size_t total = leaf->keys.size();
    const size_t rightCount = (total + 1) / 2;
    const size_t leftCount = total - rightCount;

    right->keys.assign(leaf->keys.begin() + static_cast<std::ptrdiff_t>(leftCount), leaf->keys.end());
    right->values.assign(leaf->values.begin() + static_cast<std::ptrdiff_t>(leftCount), leaf->values.end());
    leaf->keys.resize(leftCount);
    leaf->values.resize(leftCount);

    right->next = leaf->next;
    leaf->next = right;

    noteWrite(leaf);
    noteWrite(right);

    const Key splitKey = right->keys.front(); // copy up
    insertIntoParent(path, leaf, splitKey, right);
}

void BPlusTree::insertIntoParent(vector<Node*>& path, Node* left, Key splitKey, Node* right)
{
    if (left == root)
    {
        auto* newRoot = new InternalNode();
        newRoot->keys.push_back(splitKey);
        newRoot->children.push_back(left);
        newRoot->children.push_back(right);
        root = newRoot;
        noteWrite(newRoot);
        return;
    }

    // path.back() is left
    path.pop_back();
    auto* parent = static_cast<InternalNode*>(path.back());

    size_t insertIndex = 0;
    while (insertIndex < parent->keys.size() && splitKey >= parent->keys[insertIndex])
        ++insertIndex;

    parent->keys.insert(parent->keys.begin() + static_cast<std::ptrdiff_t>(insertIndex), splitKey);
    parent->children.insert(parent->children.begin() + static_cast<std::ptrdiff_t>(insertIndex + 1), right);
    noteWrite(parent);

    if (parent->keys.size() > cfg.internalMaxKeys)
        splitInternal(parent, path);
}

void BPlusTree::splitInternal(InternalNode* node, vector<Node*>& path)
{
    auto* right = new InternalNode();

    const size_t totalKeys = node->keys.size(); // overflowed: max+1
    const size_t promoteIndex = (totalKeys - 1) / 2;
    const Key promoteKey = node->keys[promoteIndex];

    right->keys.assign(node->keys.begin() + static_cast<std::ptrdiff_t>(promoteIndex + 1), node->keys.end());
    right->children.assign(node->children.begin() + static_cast<std::ptrdiff_t>(promoteIndex + 1), node->children.end());

    node->keys.resize(promoteIndex);
    node->children.resize(promoteIndex + 1);

    noteWrite(node);
    noteWrite(right);

    insertIntoParent(path, node, promoteKey, right);
}

void BPlusTree::eraseFromLeaf(LeafNode* leaf, size_t index)
{
    leaf->keys.erase(leaf->keys.begin() + static_cast<std::ptrdiff_t>(index));
    leaf->values.erase(leaf->values.begin() + static_cast<std::ptrdiff_t>(index));
    --itemCount;
    noteWrite(leaf);
}

bool BPlusTree::remove(Key key)
{
    if (root == nullptr)
        return false;

    vector<Node*> path;
    LeafNode* leaf = findLeaf(key, &path);
    if (leaf == nullptr)
        return false;

    auto it = std::lower_bound(leaf->keys.begin(), leaf->keys.end(), key);
    if (it == leaf->keys.end() || *it != key)
        return false;

    const size_t index = static_cast<size_t>(it - leaf->keys.begin());
    eraseFromLeaf(leaf, index);

    if (leaf == root)
    {
        if (leaf->keys.empty())
        {
            delete leaf;
            root = nullptr;
        }
        return true;
    }

    if (leaf->keys.size() < leafMinKeys())
        rebalanceLeaf(path);

    return true;
}

void BPlusTree::borrowLeafFromLeft(LeafNode* leaf, LeafNode* left, InternalNode* parent, size_t sepIndex)
{
    const Key borrowedKey = left->keys.back();
    const Value borrowedVal = left->values.back();
    left->keys.pop_back();
    left->values.pop_back();

    leaf->keys.insert(leaf->keys.begin(), borrowedKey);
    leaf->values.insert(leaf->values.begin(), borrowedVal);

    parent->keys[sepIndex] = leaf->keys.front();
    noteWrite(left);
    noteWrite(leaf);
    noteWrite(parent);
}

void BPlusTree::borrowLeafFromRight(LeafNode* leaf, LeafNode* right, InternalNode* parent, size_t sepIndex)
{
    const Key borrowedKey = right->keys.front();
    const Value borrowedVal = right->values.front();
    right->keys.erase(right->keys.begin());
    right->values.erase(right->values.begin());

    leaf->keys.push_back(borrowedKey);
    leaf->values.push_back(borrowedVal);

    parent->keys[sepIndex] = right->keys.front();
    noteWrite(leaf);
    noteWrite(right);
    noteWrite(parent);
}

void BPlusTree::mergeLeafWithRight(LeafNode* leaf, LeafNode* right, InternalNode* parent, size_t sepIndex)
{
    leaf->keys.insert(leaf->keys.end(), right->keys.begin(), right->keys.end());
    leaf->values.insert(leaf->values.end(), right->values.begin(), right->values.end());
    leaf->next = right->next;

    parent->keys.erase(parent->keys.begin() + static_cast<std::ptrdiff_t>(sepIndex));
    parent->children.erase(parent->children.begin() + static_cast<std::ptrdiff_t>(sepIndex + 1));

    noteWrite(leaf);
    noteWrite(parent);
    delete right;
}

void BPlusTree::rebalanceLeaf(vector<Node*>& path)
{
    auto* leaf = static_cast<LeafNode*>(path.back());
    if (leaf == root)
        return;

    auto* parent = static_cast<InternalNode*>(path[path.size() - 2]);
    size_t idx = 0;
    while (idx < parent->children.size() && parent->children[idx] != leaf)
        ++idx;

    if (idx > 0)
    {
        auto* left = static_cast<LeafNode*>(parent->children[idx - 1]);
        noteRead(left);
        if (left->keys.size() > leafMinKeys())
        {
            borrowLeafFromLeft(leaf, left, parent, idx - 1);
            return;
        }
    }

    if (idx + 1 < parent->children.size())
    {
        auto* right = static_cast<LeafNode*>(parent->children[idx + 1]);
        noteRead(right);
        if (right->keys.size() > leafMinKeys())
        {
            borrowLeafFromRight(leaf, right, parent, idx);
            return;
        }
    }

    if (idx > 0)
    {
        auto* left = static_cast<LeafNode*>(parent->children[idx - 1]);
        noteRead(left);
        mergeLeafWithRight(left, leaf, parent, idx - 1);
        path.pop_back(); // leaf merged away
    }
    else
    {
        auto* right = static_cast<LeafNode*>(parent->children[idx + 1]);
        noteRead(right);
        mergeLeafWithRight(leaf, right, parent, idx);
        path.pop_back(); // leaf
        // parent remains; leaf still exists (merged right into leaf)
    }

    // path now ends at parent
    if (parent == root)
    {
        if (parent->keys.empty())
        {
            root = parent->children.front();
            delete parent;
            noteWrite(root);
        }
        return;
    }

    if (parent->keys.size() < internalMinKeys())
        rebalanceInternal(path);
}

void BPlusTree::borrowInternalFromLeft(InternalNode* node, InternalNode* left, InternalNode* parent, size_t sepIndex)
{
    // move separator down to front of node, move left's last child and last key up
    Node* borrowedChild = left->children.back();
    Key borrowedKey = left->keys.back();
    left->children.pop_back();
    left->keys.pop_back();

    node->children.insert(node->children.begin(), borrowedChild);
    node->keys.insert(node->keys.begin(), parent->keys[sepIndex]);
    parent->keys[sepIndex] = borrowedKey;

    noteWrite(left);
    noteWrite(node);
    noteWrite(parent);
}

void BPlusTree::borrowInternalFromRight(InternalNode* node, InternalNode* right, InternalNode* parent, size_t sepIndex)
{
    Node* borrowedChild = right->children.front();
    Key borrowedKey = right->keys.front();
    right->children.erase(right->children.begin());
    right->keys.erase(right->keys.begin());

    node->keys.push_back(parent->keys[sepIndex]);
    node->children.push_back(borrowedChild);
    parent->keys[sepIndex] = borrowedKey;

    noteWrite(node);
    noteWrite(right);
    noteWrite(parent);
}

void BPlusTree::mergeInternalWithRight(InternalNode* node, InternalNode* right, InternalNode* parent, size_t sepIndex)
{
    // pull separator down
    node->keys.push_back(parent->keys[sepIndex]);
    node->keys.insert(node->keys.end(), right->keys.begin(), right->keys.end());
    node->children.insert(node->children.end(), right->children.begin(), right->children.end());

    parent->keys.erase(parent->keys.begin() + static_cast<std::ptrdiff_t>(sepIndex));
    parent->children.erase(parent->children.begin() + static_cast<std::ptrdiff_t>(sepIndex + 1));

    noteWrite(node);
    noteWrite(parent);
    delete right;
}

void BPlusTree::rebalanceInternal(vector<Node*>& path)
{
    auto* node = static_cast<InternalNode*>(path.back());
    if (node == root)
    {
        if (node->keys.empty())
        {
            root = node->children.front();
            delete node;
            noteWrite(root);
        }
        return;
    }

    auto* parent = static_cast<InternalNode*>(path[path.size() - 2]);
    size_t idx = 0;
    while (idx < parent->children.size() && parent->children[idx] != node)
        ++idx;

    if (idx > 0)
    {
        auto* left = static_cast<InternalNode*>(parent->children[idx - 1]);
        noteRead(left);
        if (left->keys.size() > internalMinKeys())
        {
            borrowInternalFromLeft(node, left, parent, idx - 1);
            return;
        }
    }

    if (idx + 1 < parent->children.size())
    {
        auto* right = static_cast<InternalNode*>(parent->children[idx + 1]);
        noteRead(right);
        if (right->keys.size() > internalMinKeys())
        {
            borrowInternalFromRight(node, right, parent, idx);
            return;
        }
    }

    if (idx > 0)
    {
        auto* left = static_cast<InternalNode*>(parent->children[idx - 1]);
        noteRead(left);
        mergeInternalWithRight(left, node, parent, idx - 1);
        path.pop_back();
    }
    else
    {
        auto* right = static_cast<InternalNode*>(parent->children[idx + 1]);
        noteRead(right);
        mergeInternalWithRight(node, right, parent, idx);
        path.pop_back();
    }

    if (parent == root)
    {
        if (parent->keys.empty())
        {
            root = parent->children.front();
            delete parent;
            noteWrite(root);
        }
        return;
    }

    if (parent->keys.size() < internalMinKeys())
        rebalanceInternal(path);
}

void BPlusTree::clear(Node* node)
{
    if (node == nullptr)
        return;

    if (!node->leaf)
    {
        auto* internal = static_cast<InternalNode*>(node);
        for (Node* child : internal->children)
            clear(child);
    }
    delete node;
}

void BPlusTree::toStringNode(const Node* node, string& out, int depth) const
{
    if (node == nullptr)
        return;

    const string indent(static_cast<size_t>(depth) * 4, ' ');

    if (node->leaf)
    {
        const auto* leaf = static_cast<const LeafNode*>(node);
        out += indent;
        out += "Leaf[";
        for (size_t i = 0; i < leaf->keys.size(); ++i)
        {
            if (i > 0)
                out += ", ";
            out += std::to_string(leaf->keys[i]);
        }
        out += "]\n";
        return;
    }

    const auto* internal = static_cast<const InternalNode*>(node);
    out += indent;
    out += "Internal[";
    for (size_t i = 0; i < internal->keys.size(); ++i)
    {
        if (i > 0)
            out += ", ";
        out += std::to_string(internal->keys[i]);
    }
    out += "]\n";

    for (Node* child : internal->children)
        toStringNode(child, out, depth + 1);
}

string BPlusTree::toString() const
{
    if (root == nullptr)
        return "(empty)\n";

    string out;
    toStringNode(root, out, 0);
    return out;
}

void BPlusTree::collectLeafKeys(const Node* node, vector<Key>& out) const
{
    if (node == nullptr)
        return;

    if (node->leaf)
    {
        const auto* leaf = static_cast<const LeafNode*>(node);
        out.insert(out.end(), leaf->keys.begin(), leaf->keys.end());
        return;
    }

    const auto* internal = static_cast<const InternalNode*>(node);
    for (const Node* child : internal->children)
        collectLeafKeys(child, out);
}

vector<BPlusTree::Key> BPlusTree::keysInOrder() const
{
    vector<Key> out;
    out.reserve(itemCount);
    collectLeafKeys(root, out);
    return out;
}
