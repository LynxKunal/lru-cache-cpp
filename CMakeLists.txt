cmake_minimum_required(VERSION 3.14)
project(lru_cache_cpp VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Header-only library target
add_library(lru_cache INTERFACE)
target_include_directories(lru_cache INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)

if(MSVC)
  set(WARN_FLAGS /W4)
else()
  set(WARN_FLAGS -Wall -Wextra -Wpedantic)
endif()

add_executable(lru_demo src/main.cpp)
target_link_libraries(lru_demo PRIVATE lru_cache)
target_compile_options(lru_demo PRIVATE ${WARN_FLAGS})

enable_testing()
add_executable(lru_tests tests/test_lru_cache.cpp)
target_link_libraries(lru_tests PRIVATE lru_cache)
target_compile_options(lru_tests PRIVATE ${WARN_FLAGS})
add_test(NAME lru_tests COMMAND lru_tests)
