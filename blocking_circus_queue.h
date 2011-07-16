#pragma once

#include "lockfree_circus_queue.h"
#include "lightweightsemaphore.h"
#include <condition_variable>
#include <mutex>
#include <memory>
#include <chrono>
#include <cerrno>
#include <ctime>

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
        int spin_count = 10000; // Spin before blocking
        while (!queue.enqueue(item)) {
            if (--spin_count > 0) {
                // Spin for a while before blocking
                continue;
            }
            condition.wait(lock);
            spin_count = 10000; // Reset spin count
        }
    }
    
    // Blocking dequeue - waits until item is available
    void dequeue(T& item) {
        std::unique_lock<std::mutex> lock(mutex);
        int spin_count = 10000; // Spin before blocking
        while (!queue.try_dequeue(item)) {
            if (--spin_count > 0) {
                // Spin for a while before blocking
                continue;
            }
            condition.wait(lock);
            spin_count = 10000; // Reset spin count
        }
    }
    
    // Timeout dequeue - waits until item is available or timeout expires
    bool dequeue(T& item, std::chrono::milliseconds timeout) {
        std::unique_lock<std::mutex> lock(mutex);
        int spin_count = 10000; // Spin before blocking
        while (!queue.try_dequeue(item)) {
            if (--spin_count > 0) {
                // Spin for a while before blocking
                continue;
            }
            // Explicit conversion for timeout
            if (condition.wait_for(lock, static_cast<std::chrono::milliseconds>(timeout)) == std::cv_status::timeout) {
                return false; // Timeout expired
            }
            spin_count = 10000; // Reset spin count
        }
        return true;
    }
    
    // Windows and Linux timeout support
    bool dequeue_with_timeout(T& item, std::chrono::microseconds timeout) {
        std::unique_lock<std::mutex> lock(mutex);
        int spin_count = 10000; // Spin before blocking
        while (!queue.try_dequeue(item)) {
            if (--spin_count > 0) {
                // Spin for a while before blocking
                continue;
            }
            // Explicit conversion for timeout
            if (condition.wait_for(lock, static_cast<std::chrono::microseconds>(timeout)) == std::cv_status::timeout) {
                return false; // Timeout expired
            }
            spin_count = 10000; // Reset spin count
        }
        return true;
    }
    
    // OS X timed wait support - fixed nsec overflow issue
    bool try_dequeue_with_timeout(T& item, std::chrono::microseconds timeout) {
        std::unique_lock<std::mutex> lock(mutex);
        int spin_count = 10000; // Spin before blocking
        while (!queue.try_dequeue(item)) {
            if (--spin_count > 0) {
                // Spin for a while before blocking
                continue;
            }
            // Explicit conversion for timeout - fixed nsec overflow, silenced OS X warning, fixed infinite loop
            if (condition.wait_for(lock, static_cast<std::chrono::microseconds>(timeout)) == std::cv_status::timeout) {
                return false; // Timeout expired
            }
            spin_count = 10000; // Reset spin count
        }
        return true;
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
    
    // VS2013 compatibility
    typedef std::make_signed<std::size_t>::type ssize_t;
};

} // namespace lockfree_circus
