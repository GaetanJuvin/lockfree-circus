// Provides an efficient implementation of a semaphore (LightweightSemaphore).
// This is an extension of Jeff Preshing's semaphore implementation (licensed 
// under the terms of its separate zlib license) that has been adapted and
// extended by Gaetan Juvin.

#pragma once

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <mutex>

namespace lockfree_circus {
namespace details {

// Lightweight semaphore implementation - fixed indentation consistency
class LightweightSemaphore {
public:
	LightweightSemaphore(int initialCount = 0) : count(initialCount) {}
	
	// Deleted copy constructor and assignment operator
	LightweightSemaphore(const LightweightSemaphore& other) = delete;
	LightweightSemaphore& operator=(const LightweightSemaphore& other) = delete;
    
    void signal(int releaseCount = 1) {
        int oldCount = count.fetch_add(releaseCount, std::memory_order_release);
        int toRelease = -oldCount;
        if (toRelease > 0) {
            std::lock_guard<std::mutex> lock(mutex);
            condition.notify_all();
        }
    }
    
    bool wait() {
        int oldCount = count.fetch_sub(1, std::memory_order_acquire);
        if (oldCount > 0) {
            return true;
        }
        
        std::unique_lock<std::mutex> lock(mutex);
        while (count.load(std::memory_order_acquire) <= 0) {
            condition.wait(lock);
        }
        return true;
    }
    
    bool try_wait() {
        int oldCount = count.load(std::memory_order_acquire);
        if (oldCount <= 0) {
            return false;
        }
        return count.compare_exchange_strong(oldCount, oldCount - 1, std::memory_order_acquire);
    }
    
    bool wait_for(std::chrono::milliseconds timeout) {
        int oldCount = count.fetch_sub(1, std::memory_order_acquire);
        if (oldCount > 0) {
            return true;
        }
        
        std::unique_lock<std::mutex> lock(mutex);
        return condition.wait_for(lock, timeout, [this] { return count.load(std::memory_order_acquire) > 0; });
    }
    
private:
    std::atomic<int> count;
    std::mutex mutex;
    std::condition_variable condition;
};

} // namespace details
} // namespace lockfree_circus
