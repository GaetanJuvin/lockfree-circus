#pragma once

#include "lockfree_circus_queue.h"
#include <condition_variable>
#include <mutex>

namespace lockfree_circus {

// Blocking wrapper around the lock-free queue
template<typename T>
class BlockingCircusQueue {
private:
    CircusQueue<T> queue;
    mutable std::mutex mutex;
    std::condition_variable condition;
    
public:
    BlockingCircusQueue(size_t max_sz = std::numeric_limits<size_t>::max()) 
        : queue(max_sz) {}
    
    // Blocking enqueue - waits until space is available
    void enqueue(T item) {
        std::unique_lock<std::mutex> lock(mutex);
        while (!queue.enqueue(item)) {
            condition.wait(lock);
        }
    }
    
    // Blocking dequeue - waits until item is available
    void dequeue(T& item) {
        std::unique_lock<std::mutex> lock(mutex);
        while (!queue.try_dequeue(item)) {
            condition.wait(lock);
        }
    }
    
    // Non-blocking try operations
    bool try_enqueue(T item) {
        std::lock_guard<std::mutex> lock(mutex);
        return queue.enqueue(item);
    }
    
    bool try_dequeue(T& item) {
        std::lock_guard<std::mutex> lock(mutex);
        return queue.try_dequeue(item);
    }
    
    // Queue state
    bool empty() const {
        std::lock_guard<std::mutex> lock(mutex);
        return queue.empty();
    }
    
    size_t size_approx() const {
        std::lock_guard<std::mutex> lock(mutex);
        return queue.size_approx();
    }
    
    // Notify waiting threads
    void notify_all() {
        condition.notify_all();
    }
};

} // namespace lockfree_circus
