# LRU Cache (C++17)

[![CI](https://github.com/OWNER/lru-cache-cpp/actions/workflows/ci.yml/badge.svg)](https://github.com/OWNER/lru-cache-cpp/actions/workflows/ci.yml)
![C++17](https://img.shields.io/badge/C%2B%2B-17-blue)
![License: MIT](https://img.shields.io/badge/license-MIT-green)

A header-only, generic **Least Recently Used (LRU) cache** in modern C++.
It combines a **hash map** and a **hand-written doubly linked list** so that
retrieval, insertion, update, deletion and eviction all run in **O(1) average time**.

![Structure of the LRU cache](assets/lru-structure.svg)

## Features

- O(1) average `get`, `put`, `erase`, `contains`, `peek`
- Automatic least-recently-used eviction once capacity is exceeded (bounded memory)
- Generic: `LRUCache<Key, Value, Hash, KeyEqual>`, works with any hashable key and move-only values
- Optional eviction callback (useful for flushing, logging or releasing resources)
- `resize()` to grow or shrink capacity at runtime
- Full rule-of-five: correct copy (recency order preserved), move and assignment
- Sentinel head/tail nodes, so there are no null-pointer special cases when linking
- Header-only: just copy `include/lru_cache.hpp`
- Tested, including a randomized comparison against a naive reference model, and checked with ASan/UBSan

## How it works

| Piece | Role |
|-------|------|
| `std::unordered_map<Key, Node*>` | key to node lookup in O(1) average |
| Doubly linked list | keeps recency order; `head->next` is the MRU entry, `tail->prev` is the LRU entry |
| Sentinel nodes | remove edge cases for empty/one-element lists |

- **get(k)**: look up the node, unlink it, relink it right after the head sentinel.
- **put(k, v)**: if present, update and move to front. Otherwise, if full, evict `tail->prev` (erase from map, unlink, delete), then insert the new node at the front.
- **erase(k)**: map lookup, unlink, delete.

Every operation does a constant number of map operations and pointer updates.

### Complexity

| Operation | Time | Notes |
|-----------|------|-------|
| `get` / `put` / `erase` / `contains` / `peek` | O(1) average | O(n) worst case only under pathological hash collisions |
| Space | O(capacity) | at most `capacity` nodes alive at any moment |

## Usage

```cpp
#include "lru_cache.hpp"
#include <iostream>
#include <string>

int main() {
    lru::LRUCache<int, std::string> cache(2);

    cache.put(1, "one");
    cache.put(2, "two");

    if (auto* v = cache.get(1)) std::cout << *v << '\n';  // "one", key 1 is now most recent

    cache.put(3, "three");             // evicts key 2 (least recently used)
    std::cout << cache.contains(2);    // 0
}
```

### API

```cpp
explicit LRUCache(size_t capacity, EvictionCallback on_evict = nullptr);

Value*       get(const Key&);            // marks as most recent, nullptr on miss
const Value* peek(const Key&) const;     // no recency change
void         put(const Key&, Value);     // insert/update, evicts LRU when full
bool         erase(const Key&);
bool         contains(const Key&) const;
void         clear();
void         resize(size_t new_capacity);
size_t       size() const;
size_t       capacity() const;
bool         empty() const;
std::vector<Key> keys_by_recency() const;  // MRU -> LRU
```

A capacity of `0` throws `std::invalid_argument`.
The cache is **not thread-safe**; wrap access in a mutex if you share it between threads.

## Build, test and run

Requires a C++17 compiler.

```bash
make test       # build and run the unit tests
make run        # run the demo + micro benchmark
make sanitize   # tests under AddressSanitizer + UndefinedBehaviorSanitizer
```

Or with CMake:

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/lru_demo
```

## Project layout

```
.
├── include/lru_cache.hpp        # the cache (header-only)
├── src/main.cpp                 # demo + micro benchmark
├── tests/test_lru_cache.cpp     # dependency-free unit tests
├── assets/lru-structure.svg     # diagram used in this README
├── Makefile
├── CMakeLists.txt
└── .github/workflows/ci.yml     # build + test on Linux/macOS, plus sanitizer job
```

## Skills demonstrated

Data structures and algorithms, object-oriented design, pointers and manual memory management,
STL containers, templates, complexity analysis, unit testing and CI.

## License

MIT, see [LICENSE](LICENSE).
