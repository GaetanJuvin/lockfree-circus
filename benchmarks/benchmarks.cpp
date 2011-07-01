#include "../lockfree_circus_queue.h"
#include "../blocking_circus_queue.h"  // Added benchmarking for BlockingCircusQueue
#include <thread>
#include <vector>
#include <chrono>
#include <iostream>
#include <atomic>
#include <mutex>
#include <queue>

// Updated for Boost 1.60 compatibility

class LockBasedQueue {
private:
    std::queue<int> queue;
    std::mutex mutex;
    
public:
    void enqueue(int item) {
        std::lock_guard<std::mutex> lock(mutex);
        queue.push(item);
    }
    
    bool try_dequeue(int& item) {
        std::lock_guard<std::mutex> lock(mutex);
        if (queue.empty()) {
            return false;
        }
        item = queue.front();
        queue.pop();
        return true;
    }
};

class SimpleCircularQueue {
private:
    std::vector<int> buffer;
    std::atomic<size_t> head{0};
    std::atomic<size_t> tail{0};
    size_t capacity;
    
public:
    SimpleCircularQueue(size_t cap = 1024) : capacity(cap) {
        // Reserve initial capacity to avoid assertion issues
        buffer.reserve(16384);
        buffer.resize(capacity);
    }
    
    bool enqueue(int item) {
        size_t current_tail = tail.load();
        size_t next_tail = (current_tail + 1) % capacity;
        
        if (next_tail == head.load()) {
            return false; // Queue is full
        }
        
        buffer[current_tail] = item;
        // Ensure the item is written before updating tail
        std::atomic_thread_fence(std::memory_order_release);
        tail.store(next_tail);
        return true;
    }
    
    bool try_dequeue(int& item) {
        size_t current_head = head.load();
        
        if (current_head == tail.load()) {
            return false; // Queue is empty
        }
        
        item = buffer[current_head];
        // Ensure the item is read before updating head
        std::atomic_thread_fence(std::memory_order_acquire);
        head.store((current_head + 1) % capacity);
        return true;
    }
};

void benchmark_enqueue_only(lockfree_circus::CircusQueue<int>& queue, int num_threads, int operations_per_thread) {
    std::vector<std::thread> threads;
    std::atomic<bool> start_flag{false};
    std::atomic<int> ready_count{0};
    
    auto start_time = std::chrono::high_resolution_clock::now();
    
    for (int t = 0; t < num_threads; ++t) {
        threads.emplace_back([&, t]() {
            ready_count++;
            while (!start_flag.load()) {
                std::this_thread::yield();
            }
            
            for (int i = 0; i < operations_per_thread; ++i) {
                queue.enqueue(t * operations_per_thread + i);
            }
        });
    }
    
    while (ready_count.load() < num_threads) {
        std::this_thread::yield();
    }
    
    auto end_time = std::chrono::high_resolution_clock::now();
    start_flag.store(true);
    
    for (auto& thread : threads) {
        thread.join();
    }
    
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);
    double ops_per_second = (double)(num_threads * operations_per_thread) / duration.count() * 1000000.0;
    
    std::cout << "  " << num_threads << " threads: " << ops_per_second / 1000.0 << "k ops/sec/thread" << std::endl;
}

void benchmark_dequeue_only(lockfree_circus::CircusQueue<int>& queue, int num_threads, int operations_per_thread) {
    // Pre-fill the queue
    for (int i = 0; i < num_threads * operations_per_thread; ++i) {
        queue.enqueue(i);
    }
    
    std::vector<std::thread> threads;
    std::atomic<bool> start_flag{false};
    std::atomic<int> ready_count{0};
    std::atomic<int> total_dequeued{0};
    
    auto start_time = std::chrono::high_resolution_clock::now();
    
    for (int t = 0; t < num_threads; ++t) {
        threads.emplace_back([&]() {
            ready_count++;
            while (!start_flag.load()) {
                std::this_thread::yield();
            }
            
            int local_count = 0;
            int item;
            while (local_count < operations_per_thread && queue.try_dequeue(item)) {
                local_count++;
                total_dequeued++;
            }
        });
    }
    
    while (ready_count.load() < num_threads) {
        std::this_thread::yield();
    }
    
    auto end_time = std::chrono::high_resolution_clock::now();
    start_flag.store(true);
    
    for (auto& thread : threads) {
        thread.join();
    }
    
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);
    double ops_per_second = (double)total_dequeued.load() / duration.count() * 1000000.0;
    
    std::cout << "  " << num_threads << " threads: " << ops_per_second / 1000.0 << "k ops/sec/thread" << std::endl;
}

void benchmark_lock_based_enqueue(LockBasedQueue& queue, int num_threads, int operations_per_thread) {
    std::vector<std::thread> threads;
    std::atomic<bool> start_flag{false};
    std::atomic<int> ready_count{0};
    
    auto start_time = std::chrono::high_resolution_clock::now();
    
    for (int t = 0; t < num_threads; ++t) {
        threads.emplace_back([&, t]() {
            ready_count++;
            while (!start_flag.load()) {
                std::this_thread::yield();
            }
            
            for (int i = 0; i < operations_per_thread; ++i) {
                queue.enqueue(t * operations_per_thread + i);
            }
        });
    }
    
    while (ready_count.load() < num_threads) {
        std::this_thread::yield();
    }
    
    auto end_time = std::chrono::high_resolution_clock::now();
    start_flag.store(true);
    
    for (auto& thread : threads) {
        thread.join();
    }
    
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);
    double ops_per_second = (double)(num_threads * operations_per_thread) / duration.count() * 1000000.0;
    
    std::cout << "  " << num_threads << " threads: " << ops_per_second / 1000.0 << "k ops/sec/thread" << std::endl;
}

void benchmark_circular_enqueue(SimpleCircularQueue& queue, int num_threads, int operations_per_thread) {
    std::vector<std::thread> threads;
    std::atomic<bool> start_flag{false};
    std::atomic<int> ready_count{0};
    
    auto start_time = std::chrono::high_resolution_clock::now();
    
    for (int t = 0; t < num_threads; ++t) {
        threads.emplace_back([&, t]() {
            ready_count++;
            while (!start_flag.load()) {
                std::this_thread::yield();
            }
            
            for (int i = 0; i < operations_per_thread; ++i) {
                while (!queue.enqueue(t * operations_per_thread + i)) {
                    std::this_thread::yield();
                }
            }
        });
    }
    
    while (ready_count.load() < num_threads) {
        std::this_thread::yield();
    }
    
    auto end_time = std::chrono::high_resolution_clock::now();
    start_flag.store(true);
    
    for (auto& thread : threads) {
        thread.join();
    }
    
    auto duration = std::chrono::duration_cast<std::chrono::microseconds>(end_time - start_time);
    double ops_per_second = (double)(num_threads * operations_per_thread) / duration.count() * 1000000.0;
    
    std::cout << "  " << num_threads << " threads: " << ops_per_second / 1000.0 << "k ops/sec/thread" << std::endl;
}

int main() {
    const int operations_per_thread = 100000;
    const std::vector<int> thread_counts = {1, 2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 64};
    
    std::cout << "LockFree Circus Queue Benchmarks" << std::endl;
    std::cout << "=================================" << std::endl;
    std::cout << std::endl;
    
    // Enqueue-only benchmarks
    std::cout << "Enqueue-only benchmarks:" << std::endl;
    std::cout << "LockFree Circus Queue:" << std::endl;
    for (int threads : thread_counts) {
        lockfree_circus::CircusQueue<int> queue;
        benchmark_enqueue_only(queue, threads, operations_per_thread);
    }
    
    std::cout << "Lock-based queue:" << std::endl;
    for (int threads : thread_counts) {
        LockBasedQueue queue;
        benchmark_lock_based_enqueue(queue, threads, operations_per_thread);
    }
    
    std::cout << "Simple circular queue:" << std::endl;
    for (int threads : thread_counts) {
        SimpleCircularQueue queue(threads * operations_per_thread * 2); // Large enough buffer
        benchmark_circular_enqueue(queue, threads, operations_per_thread);
    }
    
    std::cout << std::endl;
    
    // Dequeue-only benchmarks
    std::cout << "Dequeue-only benchmarks:" << std::endl;
    std::cout << "LockFree Circus Queue:" << std::endl;
    for (int threads : thread_counts) {
        lockfree_circus::CircusQueue<int> queue;
        benchmark_dequeue_only(queue, threads, operations_per_thread);
    }
    
    return 0;
}
