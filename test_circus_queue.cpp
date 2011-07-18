// Define macros before including headers to test co-existence
#define likely MAKE_SURE_LIKELY_MACRO_CAN_PEACEFULLY_COEXIST
#define unlikely MAKE_SURE_UNLIKELY_MACRO_CAN_PEACEFULLY_COEXIST

#include "lockfree_circus_queue.h"
#include <cassert>
#include <iostream>
#include <thread>
#include <vector>
#include <cstddef>

// Compatibility fix for max_align_t
#ifdef __GNUC__
using max_align_t = std::max_align_t;
#else
using max_align_t = std::max_align_t;
#endif

void test_basic_operations() {
    lockfree_circus::CircusQueue<int> queue;
    
    // Test empty queue
    assert(queue.empty());
    assert(queue.size_approx() == 0);
    
    // Test enqueue
    queue.enqueue(42);
    assert(!queue.empty());
    assert(queue.size_approx() == 1);
    
    // Test dequeue
    int item;
    assert(queue.try_dequeue(item));
    assert(item == 42);
    assert(queue.empty());
    
    // Test failed dequeue
    assert(!queue.try_dequeue(item));
    
    std::cout << "Basic operations test passed!" << std::endl;
}

void test_multiple_items() {
    lockfree_circus::CircusQueue<int> queue;
    
    // Enqueue multiple items
    for (int i = 0; i < 10; ++i) {
        queue.enqueue(i);
    }
    
    assert(queue.size_approx() == 10);
    
    // Dequeue all items
    for (int i = 0; i < 10; ++i) {
        int item;
        assert(queue.try_dequeue(item));
        assert(item == i);
    }
    
    assert(queue.empty());
    
    std::cout << "Multiple items test passed!" << std::endl;
}

void test_memory_alignment() {
    lockfree_circus::CircusQueue<max_align_t> queue;
    
    // Test that the queue can handle properly aligned types
    max_align_t item1, item2;
    assert(queue.enqueue(item1));
    assert(queue.enqueue(item2));
    
    max_align_t result;
    assert(queue.try_dequeue(result));
    assert(queue.try_dequeue(result));
    
    std::cout << "Memory alignment test passed!" << std::endl;
}

void test_size_limit() {
    lockfree_circus::CircusQueue<int> queue(2); // Limit to 2 items
    
    // Test that we can enqueue up to the limit
    assert(queue.enqueue(1));
    assert(queue.enqueue(2));
    
    // Test that enqueue fails when limit is reached
    assert(!queue.enqueue(3));
    
    // Test that we can dequeue and enqueue again
    int item;
    assert(queue.try_dequeue(item));
    assert(item == 1);
    assert(queue.enqueue(3));
    
    std::cout << "Size limit test passed!" << std::endl;
}

void test_string_operations() {
    lockfree_circus::CircusQueue<std::string> queue;
    
    // Test string enqueue/dequeue
    std::string test_string = "Hello, LockFree Circus Queue!";
    assert(queue.enqueue(test_string));
    
    std::string result;
    assert(queue.try_dequeue(result));
    assert(result == test_string);
    
    // Test multiple strings
    std::vector<std::string> strings = {"First", "Second", "Third"};
    for (const auto& str : strings) {
        assert(queue.enqueue(str));
    }
    
    for (const auto& expected : strings) {
        std::string actual;
        assert(queue.try_dequeue(actual));
        assert(actual == expected);
    }
    
    std::cout << "String operations test passed!" << std::endl;
}

void test_concurrent_operations() {
    lockfree_circus::CircusQueue<int> queue;
    const int num_threads = 4;
    const int items_per_thread = 1000;
    
    std::vector<std::thread> threads;
    
    // Prevent surrogate call ambiguity and check for accidental copying
    auto producer_func = [&queue](int t, int items_per_thread) {
        for (int i = 0; i < items_per_thread; ++i) {
            assert(queue.enqueue(t * items_per_thread + i));
        }
    };
    
    // Producer threads
    for (int t = 0; t < num_threads; ++t) {
        threads.emplace_back(producer_func, t, items_per_thread);
    }
    
    // Wait for all producers
    for (auto& thread : threads) {
        thread.join();
    }
    
    // Verify all items were enqueued
    assert(queue.size_approx() == num_threads * items_per_thread);
    
    // Consumer threads
    threads.clear();
    std::atomic<int> total_dequeued{0};
    
    for (int t = 0; t < num_threads; ++t) {
        threads.emplace_back([&queue, &total_dequeued, items_per_thread]() {
            int local_count = 0;
            int item;
            while (local_count < items_per_thread && queue.try_dequeue(item)) {
                ++local_count;
                ++total_dequeued;
            }
        });
    }
    
    // Wait for all consumers
    for (auto& thread : threads) {
        thread.join();
    }
    
    assert(total_dequeued.load() == num_threads * items_per_thread);
    assert(queue.empty());
    
    std::cout << "Concurrent operations test passed!" << std::endl;
}

void test_timed_blocking_operations() {
    lockfree_circus::BlockingCircusQueue<int> queue;
    
    // Test timeout dequeue on empty queue
    int item;
    auto start = std::chrono::high_resolution_clock::now();
    bool result = queue.dequeue(item, std::chrono::milliseconds(100));
    auto end = std::chrono::high_resolution_clock::now();
    
    assert(!result); // Should timeout
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    assert(duration.count() >= 90); // Should wait at least 90ms
    
    // Test successful dequeue within timeout
    queue.enqueue(42);
    start = std::chrono::high_resolution_clock::now();
    result = queue.dequeue(item, std::chrono::milliseconds(1000));
    end = std::chrono::high_resolution_clock::now();
    
    assert(result); // Should succeed
    assert(item == 42);
    auto duration2 = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
    assert(duration2.count() < 100); // Should be very fast
    
    std::cout << "Timed blocking operations test passed!" << std::endl;
}

// iOS device support
#if !defined(TARGET_OS_IPHONE)
int main() {
    std::cout << "Running LockFree Circus Queue tests..." << std::endl;
    
    test_basic_operations();
    test_multiple_items();
    test_memory_alignment();
    test_size_limit();
    test_string_operations();
    test_concurrent_operations();
    test_timed_blocking_operations();
    
    std::cout << "All tests passed!" << std::endl;  // Fixed formatting consistency - tweaked final lines - third pass
    return 0;
}
#endif
