#pragma once

#include <stdexcept>

// Lab 21: Skip Lists; Probabilistic Search Structures

template <typename Key, typename Value>
SkipList<Key, Value>::SkipList(std::size_t maxLevel, double probability, unsigned int seed)
    : head_(nullptr), size_(0), maxLevel_(maxLevel), probability_(probability),
      generator_(seed), distribution_(0.0, 1.0) {
    if (maxLevel == 0) {
        throw std::invalid_argument("maxLevel must be greater than 0");
    }
    if (!(probability > 0.0 && probability < 1.0)) {
        throw std::invalid_argument("probability must be between 0 and 1");
    }

    // The sentinel's key and value are never read. It is as tall as the list
    // can get, so every level has a starting point.
    head_ = new Node(Key{}, Value{}, maxLevel_);
}

template <typename Key, typename Value>
SkipList<Key, Value>::~SkipList() { clear(); }

template <typename Key, typename Value>
SkipList<Key, Value>::SkipList(SkipList&& other) noexcept
    : head_(other.head_), size_(other.size_), maxLevel_(other.maxLevel_),
      probability_(other.probability_), generator_(std::move(other.generator_)),
      distribution_(other.distribution_) {
    other.head_ = nullptr;
    other.size_ = 0;
}

template <typename Key, typename Value>
SkipList<Key, Value>& SkipList<Key, Value>::operator=(SkipList&& other) noexcept {
    if (this != &other) {
        clear();
        head_ = other.head_;
        size_ = other.size_;
        maxLevel_ = other.maxLevel_;
        probability_ = other.probability_;
        generator_ = std::move(other.generator_);
        distribution_ = other.distribution_;
        other.head_ = nullptr;
        other.size_ = 0;
    }
    return *this;
}

template <typename Key, typename Value>
std::size_t SkipList<Key, Value>::randomLevel() {
    std::size_t level = 0;
    while (level < maxLevel_ && distribution_(generator_) < probability_) {
        ++level;
    }
    return level;
}

template <typename Key, typename Value>
void SkipList<Key, Value>::clear() {
    // Level 0 contains every node, and starting at head_ also frees the sentinel.
    // A moved-from list has a null head_, so this loop simply does nothing.
    Node* current = head_;
    while (current != nullptr) {
        Node* next = current->forward[0];
        delete current;
        current = next;
    }
    head_ = nullptr;
    size_ = 0;
}

template <typename Key, typename Value>
bool SkipList<Key, Value>::insert(const Key& key, const Value& value) {
    if (head_ == nullptr) {
        throw std::logic_error("cannot insert into a moved-from SkipList");
    }

    // predecessors[i] is the last node before the key's position on level i.
    std::vector<Node*> predecessors(maxLevel_ + 1, nullptr);
    Node* current = head_;

    for (std::size_t i = maxLevel_ + 1; i-- > 0;) {
        while (current->forward[i] != nullptr && current->forward[i]->key < key) {
            current = current->forward[i];
        }
        predecessors[i] = current;
    }

    // The next node on level 0 is the only place the key could already be.
    Node* candidate = current->forward[0];
    if (candidate != nullptr && !(key < candidate->key)) {
        candidate->value = value;
        return false;
    }

    const std::size_t level = randomLevel();
    Node* node = new Node(key, value, level);

    for (std::size_t i = 0; i <= level; ++i) {
        node->forward[i] = predecessors[i]->forward[i];
        predecessors[i]->forward[i] = node;
    }

    ++size_;
    return true;
}

template <typename Key, typename Value>
bool SkipList<Key, Value>::erase(const Key& key) {
    if (head_ == nullptr) {
        return false;
    }

    std::vector<Node*> predecessors(maxLevel_ + 1, nullptr);
    Node* current = head_;

    for (std::size_t i = maxLevel_ + 1; i-- > 0;) {
        while (current->forward[i] != nullptr && current->forward[i]->key < key) {
            current = current->forward[i];
        }
        predecessors[i] = current;
    }

    Node* target = current->forward[0];
    if (target == nullptr || key < target->key) {
        return false;
    }

    // The node's forward vector has one pointer per level it occupies.
    for (std::size_t i = 0; i < target->forward.size(); ++i) {
        predecessors[i]->forward[i] = target->forward[i];
    }

    delete target;
    --size_;
    return true;
}

template <typename Key, typename Value>
bool SkipList<Key, Value>::contains(const Key& key) const { return find(key) != nullptr; }

template <typename Key, typename Value>
Value* SkipList<Key, Value>::find(const Key& key) {
    if (head_ == nullptr) {
        return nullptr;
    }

    Node* current = head_;
    for (std::size_t i = maxLevel_ + 1; i-- > 0;) {
        while (current->forward[i] != nullptr && current->forward[i]->key < key) {
            current = current->forward[i];
        }
    }

    Node* candidate = current->forward[0];
    if (candidate != nullptr && !(key < candidate->key)) {
        return &candidate->value;
    }
    return nullptr;
}

template <typename Key, typename Value>
const Value* SkipList<Key, Value>::find(const Key& key) const {
    if (head_ == nullptr) {
        return nullptr;
    }

    const Node* current = head_;
    for (std::size_t i = maxLevel_ + 1; i-- > 0;) {
        while (current->forward[i] != nullptr && current->forward[i]->key < key) {
            current = current->forward[i];
        }
    }

    const Node* candidate = current->forward[0];
    if (candidate != nullptr && !(key < candidate->key)) {
        return &candidate->value;
    }
    return nullptr;
}

template <typename Key, typename Value>
std::size_t SkipList<Key, Value>::size() const noexcept { return size_; }

template <typename Key, typename Value>
bool SkipList<Key, Value>::empty() const noexcept { return size_ == 0; }

template <typename Key, typename Value>
std::vector<std::pair<Key, Value>> SkipList<Key, Value>::items() const {
    std::vector<std::pair<Key, Value>> result;
    if (head_ == nullptr) {
        return result;
    }

    result.reserve(size_);
    for (const Node* current = head_->forward[0]; current != nullptr; current = current->forward[0]) {
        result.emplace_back(current->key, current->value);
    }
    return result;
}

template <typename Key, typename Value>
std::size_t SkipList<Key, Value>::levelCount() const noexcept {
    return head_ ? head_->forward.size() : 0;
}
