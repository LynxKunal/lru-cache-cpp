// Dependency-free unit tests for lru::LRUCache.
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "lru_cache.hpp"

static int g_failures = 0;
static int g_checks = 0;

#define CHECK(cond)                                                              \
    do {                                                                         \
        ++g_checks;                                                              \
        if (!(cond)) {                                                           \
            ++g_failures;                                                        \
            std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << "  " #cond "\n"; \
        }                                                                        \
    } while (0)

using Order = std::vector<int>;

static void test_basic_put_get() {
    lru::LRUCache<int, std::string> c(2);
    CHECK(c.empty());
    c.put(1, "a");
    c.put(2, "b");
    CHECK(c.size() == 2);
    CHECK(c.get(1) && *c.get(1) == "a");
    CHECK(c.get(2) && *c.get(2) == "b");
    CHECK(c.get(99) == nullptr);
}

static void test_eviction_order() {
    lru::LRUCache<int, int> c(2);
    c.put(1, 1);
    c.put(2, 2);
    c.put(3, 3);  // evicts 1
    CHECK(!c.contains(1));
    CHECK(c.contains(2) && c.contains(3));
    CHECK(c.size() == 2);
}

static void test_get_refreshes_recency() {
    lru::LRUCache<int, int> c(2);
    c.put(1, 1);
    c.put(2, 2);
    CHECK(c.get(1) != nullptr);  // 1 is now MRU
    c.put(3, 3);                 // evicts 2, not 1
    CHECK(c.contains(1));
    CHECK(!c.contains(2));
    CHECK(c.contains(3));
}

static void test_update_existing_key() {
    lru::LRUCache<int, int> c(2);
    c.put(1, 10);
    c.put(2, 20);
    c.put(1, 11);  // update, no growth, becomes MRU
    CHECK(c.size() == 2);
    CHECK(*c.get(1) == 11);
    c.put(3, 30);  // evicts 2
    CHECK(!c.contains(2));
    CHECK(c.contains(1) && c.contains(3));
}

static void test_peek_does_not_change_order() {
    lru::LRUCache<int, int> c(2);
    c.put(1, 1);
    c.put(2, 2);
    CHECK(c.peek(1) != nullptr);
    CHECK((c.keys_by_recency() == Order{2, 1}));
    c.put(3, 3);  // 1 is still LRU, so it is evicted
    CHECK(!c.contains(1));
}

static void test_recency_listing() {
    lru::LRUCache<int, int> c(3);
    c.put(1, 1);
    c.put(2, 2);
    c.put(3, 3);
    CHECK((c.keys_by_recency() == Order{3, 2, 1}));
    c.get(1);
    CHECK((c.keys_by_recency() == Order{1, 3, 2}));
    c.get(1);  // already MRU
    CHECK((c.keys_by_recency() == Order{1, 3, 2}));
}

static void test_erase_and_clear() {
    lru::LRUCache<int, int> c(3);
    c.put(1, 1);
    c.put(2, 2);
    c.put(3, 3);
    CHECK(c.erase(2));
    CHECK(!c.erase(2));
    CHECK(c.size() == 2);
    CHECK((c.keys_by_recency() == Order{3, 1}));
    c.clear();
    CHECK(c.empty());
    c.put(7, 7);  // still usable after clear
    CHECK(*c.get(7) == 7);
}

static void test_capacity_one() {
    lru::LRUCache<int, int> c(1);
    c.put(1, 1);
    c.put(2, 2);
    CHECK(!c.contains(1));
    CHECK(*c.get(2) == 2);
    c.put(2, 22);
    CHECK(*c.get(2) == 22);
    CHECK(c.size() == 1);
}

static void test_zero_capacity_throws() {
    bool threw = false;
    try {
        lru::LRUCache<int, int> c(0);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    CHECK(threw);
}

static void test_eviction_callback() {
    std::vector<int> evicted;
    lru::LRUCache<int, int> c(2, [&](const int& k, int&) { evicted.push_back(k); });
    c.put(1, 1);
    c.put(2, 2);
    c.put(3, 3);
    c.put(4, 4);
    CHECK((evicted == Order{1, 2}));
    c.erase(3);  // explicit erase is not an eviction
    CHECK(evicted.size() == 2);
}

static void test_resize() {
    lru::LRUCache<int, int> c(4);
    for (int i = 1; i <= 4; ++i) c.put(i, i);
    c.resize(2);
    CHECK(c.capacity() == 2);
    CHECK(c.size() == 2);
    CHECK((c.keys_by_recency() == Order{4, 3}));
    c.resize(5);
    c.put(10, 10);
    c.put(11, 11);
    CHECK(c.size() == 4);
}

static void test_copy_and_move() {
    lru::LRUCache<int, int> a(3);
    a.put(1, 1);
    a.put(2, 2);
    a.put(3, 3);

    lru::LRUCache<int, int> b(a);  // copy keeps recency order
    CHECK((b.keys_by_recency() == a.keys_by_recency()));
    b.put(4, 4);
    CHECK(a.contains(1));  // copy is independent
    CHECK(!b.contains(1));

    lru::LRUCache<int, int> c(std::move(a));
    CHECK((c.keys_by_recency() == Order{3, 2, 1}));

    lru::LRUCache<int, int> d(1);
    d = c;  // copy assignment
    CHECK(d.capacity() == 3 && d.size() == 3);
    d = std::move(b);  // move assignment
    CHECK(d.contains(4));
}

static void test_move_only_value() {
    lru::LRUCache<int, std::unique_ptr<int>> c(2);
    c.put(1, std::make_unique<int>(10));
    c.put(2, std::make_unique<int>(20));
    c.put(3, std::make_unique<int>(30));
    CHECK(!c.contains(1));
    CHECK(c.get(3) && **c.get(3) == 30);
}

static void test_string_keys() {
    lru::LRUCache<std::string, int> c(2);
    c.put("x", 1);
    c.put("y", 2);
    c.get("x");
    c.put("z", 3);
    CHECK(c.contains("x") && c.contains("z") && !c.contains("y"));
}

static void test_stress_matches_model() {
    // Compare against a naive O(n) reference implementation.
    const int cap = 8;
    lru::LRUCache<int, int> c(cap);
    std::vector<std::pair<int, int>> model;  // front = MRU
    unsigned seed = 12345;
    auto next = [&] { seed = seed * 1103515245u + 12345u; return (seed >> 16) & 0x7fff; };
    for (int i = 0; i < 20000; ++i) {
        int k = static_cast<int>(next() % 20);
        if (next() % 2 == 0) {
            int v = static_cast<int>(next());
            c.put(k, v);
            for (auto it = model.begin(); it != model.end(); ++it)
                if (it->first == k) { model.erase(it); break; }
            model.insert(model.begin(), {k, v});
            if (model.size() > static_cast<std::size_t>(cap)) model.pop_back();
        } else {
            int* got = c.get(k);
            bool found = false;
            for (auto it = model.begin(); it != model.end(); ++it) {
                if (it->first == k) {
                    found = true;
                    auto e = *it;
                    model.erase(it);
                    model.insert(model.begin(), e);
                    CHECK(got && *got == e.second);
                    break;
                }
            }
            if (!found) CHECK(got == nullptr);
        }
    }
    Order expected;
    for (auto& e : model) expected.push_back(e.first);
    CHECK(c.keys_by_recency() == expected);
}

int main() {
    test_basic_put_get();
    test_eviction_order();
    test_get_refreshes_recency();
    test_update_existing_key();
    test_peek_does_not_change_order();
    test_recency_listing();
    test_erase_and_clear();
    test_capacity_one();
    test_zero_capacity_throws();
    test_eviction_callback();
    test_resize();
    test_copy_and_move();
    test_move_only_value();
    test_string_keys();
    test_stress_matches_model();

    std::cout << (g_checks - g_failures) << "/" << g_checks << " checks passed\n";
    return g_failures == 0 ? 0 : 1;
}
