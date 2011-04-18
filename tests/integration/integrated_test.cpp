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

int main() {
    std::cout << "Running LockFree Circus Queue integration tests..." << std::endl;
    
    test_basic_integration();
    test_string_integration();
    test_concurrent_integration();
    
    std::cout << "All integration tests passed!" << std::endl;
    return 0;
}
