// lru_cache.hpp - Header-only, generic LRU (Least Recently Used) cache.
//
// Design
//   * std::unordered_map<K, Node*> gives O(1) average key lookup.
//   * A hand-written doubly linked list (with two sentinel nodes) keeps entries
//     ordered by recency: head->next is the MOST recently used entry and
//     tail->prev is the LEAST recently used one.
//   * Every operation touches the map a constant number of times and relinks a
//     constant number of pointers, so get / put / erase are O(1) on average.
//   * Memory is bounded: at most `capacity` nodes are alive at any moment.
//
// Complexity
//   get, put, erase, contains, peek : O(1) average, O(n) worst case (hash collisions)
//   Space                            : O(capacity)

#ifndef LRU_CACHE_HPP
#define LRU_CACHE_HPP

#include <cstddef>
#include <functional>
#include <stdexcept>
#include <unordered_map>
#include <utility>
#include <vector>

namespace lru {

template <typename Key, typename Value,
          typename Hash = std::hash<Key>,
          typename KeyEqual = std::equal_to<Key>>
class LRUCache {
public:
    // Called with the evicted entry whenever capacity forces an eviction.
    using EvictionCallback = std::function<void(const Key&, Value&)>;

    explicit LRUCache(std::size_t capacity, EvictionCallback on_evict = nullptr)
        : capacity_(capacity), on_evict_(std::move(on_evict)) {
        if (capacity_ == 0) {
            throw std::invalid_argument("LRUCache capacity must be greater than zero");
        }
        init_sentinels();
        map_.reserve(capacity_);
    }

    ~LRUCache() { destroy(); }

    // Copy: rebuild from least- to most-recent so that recency order is preserved.
    LRUCache(const LRUCache& other)
        : capacity_(other.capacity_), on_evict_(other.on_evict_) {
        init_sentinels();
        map_.reserve(capacity_);
        for (const Node* n = other.tail_->prev; n != other.head_; n = n->prev) {
            push_front(new Node(n->key, n->value));
        }
    }

    LRUCache(LRUCache&& other) noexcept
        : capacity_(other.capacity_),
          on_evict_(std::move(other.on_evict_)),
          map_(std::move(other.map_)),
          head_(other.head_),
          tail_(other.tail_) {
        other.head_ = other.tail_ = nullptr;
        other.map_.clear();
    }

    // Copy-and-swap handles both copy and move assignment.
    LRUCache& operator=(LRUCache other) noexcept {
        swap(other);
        return *this;
    }

    void swap(LRUCache& other) noexcept {
        std::swap(capacity_, other.capacity_);
        std::swap(on_evict_, other.on_evict_);
        std::swap(map_, other.map_);
        std::swap(head_, other.head_);
        std::swap(tail_, other.tail_);
    }

    // Returns a pointer to the value and marks the entry most recently used,
    // or nullptr on a miss.
    Value* get(const Key& key) {
        auto it = map_.find(key);
        if (it == map_.end()) return nullptr;
        move_to_front(it->second);
        return &it->second->value;
    }

    // Looks at a value WITHOUT changing recency.
    const Value* peek(const Key& key) const {
        auto it = map_.find(key);
        return it == map_.end() ? nullptr : &it->second->value;
    }

    bool contains(const Key& key) const { return map_.find(key) != map_.end(); }

    // Inserts or updates. The entry becomes the most recently used. If the cache
    // is full, the least recently used entry is evicted first.
    void put(const Key& key, Value value) {
        auto it = map_.find(key);
        if (it != map_.end()) {
            it->second->value = std::move(value);
            move_to_front(it->second);
            return;
        }
        if (map_.size() == capacity_) evict_lru();
        push_front(new Node(key, std::move(value)));
    }

    // Removes an entry. Returns true if it existed.
    bool erase(const Key& key) {
        auto it = map_.find(key);
        if (it == map_.end()) return false;
        Node* node = it->second;
        unlink(node);
        map_.erase(it);
        delete node;
        return true;
    }

    void clear() {
        Node* cur = head_->next;
        while (cur != tail_) {
            Node* next = cur->next;
            delete cur;
            cur = next;
        }
        head_->next = tail_;
        tail_->prev = head_;
        map_.clear();
    }

    std::size_t size() const noexcept { return map_.size(); }
    std::size_t capacity() const noexcept { return capacity_; }
    bool empty() const noexcept { return map_.empty(); }

    // Changes the capacity, evicting least recently used entries if it shrinks.
    void resize(std::size_t new_capacity) {
        if (new_capacity == 0) {
            throw std::invalid_argument("LRUCache capacity must be greater than zero");
        }
        capacity_ = new_capacity;
        while (map_.size() > capacity_) evict_lru();
    }

    // Keys ordered from most to least recently used (useful for tests/debugging).
    std::vector<Key> keys_by_recency() const {
        std::vector<Key> out;
        out.reserve(map_.size());
        for (const Node* n = head_->next; n != tail_; n = n->next) out.push_back(n->key);
        return out;
    }

private:
    struct Node {
        Key key;
        Value value;
        Node* prev = nullptr;
        Node* next = nullptr;
        Node() = default;  // sentinels
        Node(const Key& k, Value v) : key(k), value(std::move(v)) {}
    };

    void init_sentinels() {
        head_ = new Node();
        tail_ = new Node();
        head_->next = tail_;
        tail_->prev = head_;
    }

    void destroy() noexcept {
        if (!head_) return;  // moved-from
        Node* cur = head_;
        while (cur) {
            Node* next = cur->next;
            delete cur;
            cur = next;
        }
        head_ = tail_ = nullptr;
    }

    static void unlink(Node* n) noexcept {
        n->prev->next = n->next;
        n->next->prev = n->prev;
    }

    void insert_after_head(Node* n) noexcept {
        n->next = head_->next;
        n->prev = head_;
        head_->next->prev = n;
        head_->next = n;
    }

    void push_front(Node* n) {
        try {
            map_.emplace(n->key, n);
        } catch (...) {
            delete n;
            throw;
        }
        insert_after_head(n);
    }

    void move_to_front(Node* n) noexcept {
        if (head_->next == n) return;
        unlink(n);
        insert_after_head(n);
    }

    void evict_lru() {
        Node* victim = tail_->prev;
        if (victim == head_) return;
        if (on_evict_) on_evict_(victim->key, victim->value);
        unlink(victim);
        map_.erase(victim->key);
        delete victim;
    }

    std::size_t capacity_;
    EvictionCallback on_evict_;
    std::unordered_map<Key, Node*, Hash, KeyEqual> map_;
    Node* head_ = nullptr;  // sentinel: head_->next is the MRU entry
    Node* tail_ = nullptr;  // sentinel: tail_->prev is the LRU entry
};

}  // namespace lru

#endif  // LRU_CACHE_HPP
