#include "memory/memory_index.h"

#include <algorithm>
#include <utility>
#include <vector>

MemoryIndex::~MemoryIndex() { clear(); }

MemoryIndex::Node** MemoryIndex::link_to(std::uint64_t id) noexcept {
    Node** link = &root_;
    while (*link != nullptr && (*link)->rec.id != id) {
        Node* node = *link;
        link = id < node->rec.id ? &node->left : &node->right;
    }
    return link;
}

bool MemoryIndex::insert(MemoryRecord rec) {
    Node** link = link_to(rec.id);
    if (*link != nullptr) return false;

    *link = new Node{std::move(rec)};
    ++count_;
    return true;
}

const MemoryRecord* MemoryIndex::find(std::uint64_t id) const {
    const Node* node = root_;
    while (node != nullptr) {
        if (node->rec.id == id) return &node->rec;
        node = id < node->rec.id ? node->left : node->right;
    }
    return nullptr;
}

bool MemoryIndex::remove(std::uint64_t id) {
    Node** link = link_to(id);
    Node* victim = *link;
    if (victim == nullptr) return false;

    if (victim->left != nullptr && victim->right != nullptr) {
        // The successor has no left child. Preserve its right subtree.
        Node** successor_link = &victim->right;
        while ((*successor_link)->left != nullptr) {
            successor_link = &(*successor_link)->left;
        }
        Node* successor = *successor_link;
        victim->rec = std::move(successor->rec);
        link = successor_link;
        victim = successor;
    }

    *link = victim->left != nullptr ? victim->left : victim->right;
    delete victim;
    --count_;
    return true;
}

std::size_t MemoryIndex::size() const noexcept { return count_; }

std::size_t MemoryIndex::height_of(const Node* node) {
    if (node == nullptr) return 0;
    return 1 + std::max(height_of(node->left), height_of(node->right));
}

std::size_t MemoryIndex::height() const { return height_of(root_); }

void MemoryIndex::for_each_in_order(const std::function<void(const MemoryRecord&)>& fn) const {
    std::vector<const Node*> pending;
    const Node* node = root_;
    while (node != nullptr || !pending.empty()) {
        while (node != nullptr) {
            pending.push_back(node);
            node = node->left;
        }
        node = pending.back();
        pending.pop_back();
        fn(node->rec);
        node = node->right;
    }
}

void MemoryIndex::destroy(Node* node) noexcept {
    if (node == nullptr) return;
    destroy(node->left);
    destroy(node->right);
    delete node;
}

void MemoryIndex::clear() {
    destroy(root_);
    root_ = nullptr;
    count_ = 0;
}
