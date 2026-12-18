CXX      ?= g++
CXXFLAGS ?= -std=c++17 -O2 -Wall -Wextra -Wpedantic -Iinclude

BUILD := build

all: $(BUILD)/demo $(BUILD)/tests

$(BUILD)/demo: src/main.cpp include/lru_cache.hpp | $(BUILD)
	$(CXX) $(CXXFLAGS) src/main.cpp -o $@

$(BUILD)/tests: tests/test_lru_cache.cpp include/lru_cache.hpp | $(BUILD)
	$(CXX) $(CXXFLAGS) tests/test_lru_cache.cpp -o $@

$(BUILD):
	mkdir -p $(BUILD)

test: $(BUILD)/tests
	./$(BUILD)/tests

run: $(BUILD)/demo
	./$(BUILD)/demo

# Build and run the tests with AddressSanitizer + UndefinedBehaviorSanitizer.
sanitize: | $(BUILD)
	$(CXX) -std=c++17 -g -O1 -Wall -Wextra -Iinclude -fsanitize=address,undefined \
		tests/test_lru_cache.cpp -o $(BUILD)/tests_san
	./$(BUILD)/tests_san

clean:
	rm -rf $(BUILD)

.PHONY: all test run sanitize clean
