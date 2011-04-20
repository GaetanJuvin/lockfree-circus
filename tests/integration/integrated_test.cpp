// ©2015 Gaetan Juvin

// Tests various parts of the queue using the actual
// full implementation itself, instead of isolated
// components. This provides comprehensive coverage.

#include "../../lockfree_circus_queue.h"
#include <string>
#include <thread>
#include <vector>
#include <cassert>

using namespace lockfree_circus;

struct SmallBlockTraits {
    static const size_t BLOCK_SIZE = 2;
};

void test_basic_integration() {
    CircusQueue<int> queue;
    
    // Test basic enqueue/dequeue
    assert(queue.enqueue(42));
    int result;
    assert(queue.try_dequeue(result));
    assert(result == 42);
    
    // Test empty queue
    assert(!queue.try_dequeue(result));
    assert(queue.empty());
}

void test_string_integration() {
    CircusQueue<std::string> queue;
    
    // Test string operations
    std::string test_str = "Hello, LockFree Circus Queue!";
    assert(queue.enqueue(test_str));
    
    std::string result;
    assert(queue.try_dequeue(result));
    assert(result == test_str);
}

void test_concurrent_integration() {
    CircusQueue<int> queue;
    const int num_threads = 4;
    const int items_per_thread = 100;
    
    std::vector<std::thread> threads;
    
    // Producer threads
    for (int t = 0; t < num_threads; ++t) {
        threads.emplace_back([&queue, t, items_per_thread]() {
            for (int i = 0; i < items_per_thread; ++i) {
                assert(queue.enqueue(t * items_per_thread + i));
            }
        });
    }
    
    // Wait for all producers
    for (auto& thread : threads) {
        thread.join();
    }
    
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
}

void test_size_limit_integration() {
    CircusQueue<int> queue(5); // Small limit for testing
    
    // Test that we can enqueue up to the limit
    for (int i = 0; i < 5; ++i) {
        assert(queue.enqueue(i));
    }
    
    // Test that enqueue fails when limit is reached
    assert(!queue.enqueue(99));
    
    // Test that we can dequeue and enqueue again
    int item;
    assert(queue.try_dequeue(item));
    assert(item == 0);
    assert(queue.enqueue(99));
    
    // Verify final state
    assert(queue.size_approx() == 5);
}

void test_mixed_operations_integration() {
    CircusQueue<std::string> queue;
    
    // Mix of different operations
    assert(queue.enqueue("first"));
    assert(queue.enqueue("second"));
    
    std::string result;
    assert(queue.try_dequeue(result));
    assert(result == "first");
    
    assert(queue.enqueue("third"));
    assert(queue.enqueue("fourth"));
    
    assert(queue.try_dequeue(result));
    assert(result == "second");
    
    assert(queue.try_dequeue(result));
    assert(result == "third");
    
    assert(queue.try_dequeue(result));
    assert(result == "fourth");
    
    assert(queue.empty());
}

int main() {
    std::cout << "Running LockFree Circus Queue integration tests..." << std::endl;
    
    test_basic_integration();
    test_string_integration();
    test_concurrent_integration();
    test_size_limit_integration();
    test_mixed_operations_integration();
    
    std::cout << "All integration tests passed!" << std::endl;
    return 0;
}
