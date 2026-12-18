// Demo: walks through LRU cache behaviour and runs a small benchmark.
#include <chrono>
#include <iostream>
#include <random>
#include <string>

#include "lru_cache.hpp"

static void print_order(const lru::LRUCache<int, std::string>& cache, const char* label) {
    std::cout << label << " [MRU -> LRU]: ";
    for (int k : cache.keys_by_recency()) std::cout << k << ' ';
    std::cout << '\n';
}

int main() {
    std::cout << "=== LRU Cache demo (capacity 3) ===\n";
    lru::LRUCache<int, std::string> cache(3, [](const int& k, std::string& v) {
        std::cout << "  evicted key " << k << " (\"" << v << "\")\n";
    });

    cache.put(1, "one");
    cache.put(2, "two");
    cache.put(3, "three");
    print_order(cache, "after put 1,2,3  ");

    if (auto* v = cache.get(1)) std::cout << "get(1) -> " << *v << '\n';
    print_order(cache, "after get(1)     ");

    std::cout << "put(4) triggers eviction of the least recently used key:\n";
    cache.put(4, "four");
    print_order(cache, "after put(4)     ");

    std::cout << "get(2) -> " << (cache.get(2) ? "hit" : "miss (was evicted)") << '\n';

    cache.put(3, "THREE");  // update moves key 3 to the front
    print_order(cache, "after update(3)  ");

    // Micro benchmark: O(1) average work per operation. Larger capacities can
    // still run slower per op because of CPU cache misses, not algorithmic cost.
    std::cout << "\n=== Micro benchmark ===\n";
    std::mt19937 rng(42);
    for (std::size_t cap : {1000u, 10000u, 100000u}) {
        lru::LRUCache<int, int> c(cap);
        std::uniform_int_distribution<int> dist(0, static_cast<int>(cap) * 2);
        const int ops = 1000000;
        std::size_t hits = 0;
        auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < ops; ++i) {
            int k = dist(rng);
            if (c.get(k)) ++hits; else c.put(k, k);
        }
        auto t1 = std::chrono::steady_clock::now();
        double ns = std::chrono::duration<double, std::nano>(t1 - t0).count() / ops;
        std::cout << "capacity " << cap << ": " << ns << " ns/op, hit rate "
                  << (100.0 * hits / ops) << "%\n";
    }
    return 0;
}
