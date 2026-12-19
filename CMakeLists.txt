cmake_minimum_required(VERSION 3.24)
project(DataStructures VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Header-only INTERFACE library exposing all 13 data structures under data_structures/<topic>/<name>/<name>.hpp.
add_library(data_structures INTERFACE)
target_include_directories(data_structures INTERFACE ${CMAKE_CURRENT_SOURCE_DIR})
target_compile_features(data_structures INTERFACE cxx_std_23)

option(DS_BUILD_TESTS "Build dedicated GoogleTest suites for all 13 data structures" ON)

if(DS_BUILD_TESTS)
    include(CTest)
    enable_testing()
    include(FetchContent)

    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        googletest
        GIT_REPOSITORY https://github.com/google/googletest.git
        GIT_TAG        v1.15.2
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(googletest)
    include(GoogleTest)

    function(add_ds_test target_name test_source)
        add_executable(${target_name} ${test_source})
        target_link_libraries(${target_name} PRIVATE data_structures GTest::gtest_main)
        if(MSVC)
            target_compile_options(${target_name} PRIVATE /W4 /permissive- /utf-8)
        else()
            target_compile_options(${target_name} PRIVATE -Wall -Wextra -Wpedantic)
        endif()
        gtest_discover_tests(${target_name} DISCOVERY_MODE PRE_TEST DISCOVERY_TIMEOUT 30)
    endfunction()

    # Balanced & Multi-Way Trees (3)
    add_ds_test(test_avl_tree         data_structures/trees/avl_tree/avl_tree_test.cpp)
    add_ds_test(test_rb_tree          data_structures/trees/rb_tree/rb_tree_test.cpp)
    add_ds_test(test_b_tree           data_structures/trees/b_tree/b_tree_test.cpp)

    # Range Query Structures (3)
    add_ds_test(test_fenwick_tree     data_structures/range_queries/fenwick_tree/fenwick_tree_test.cpp)
    add_ds_test(test_segment_tree     data_structures/range_queries/segment_tree/segment_tree_test.cpp)
    add_ds_test(test_sparse_table     data_structures/range_queries/sparse_table/sparse_table_test.cpp)

    # String Structures (2)
    add_ds_test(test_trie             data_structures/strings/trie/trie_test.cpp)
    add_ds_test(test_aho_corasick     data_structures/strings/aho_corasick/aho_corasick_test.cpp)

    # Sequences & Probabilistic Structures (4)
    add_ds_test(test_ring_buffer      data_structures/sequences/ring_buffer/ring_buffer_test.cpp)
    add_ds_test(test_xor_linked_list  data_structures/sequences/xor_linked_list/xor_linked_list_test.cpp)
    add_ds_test(test_skip_list        data_structures/sequences/skip_list/skip_list_test.cpp)
    add_ds_test(test_mru_queue        data_structures/sequences/mru_queue/mru_queue_test.cpp)

    # Disjoint Set (1)
    add_ds_test(test_union_find       data_structures/disjoint_set/union_find/union_find_test.cpp)
endif()
