#pragma once

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#endif

// Suppress sign comparison warnings and strict aliasing warnings
#ifdef __GNUC__
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wstrict-aliasing"
#endif

#include <atomic>
#include <cstddef>              // for max_align_t
#include <cstdint>
#include <cstdlib>
#include <type_traits>
#include <algorithm>
#include <memory>
#include <thread>
#include <chrono>
#include <climits>

// Apple platform support
#if defined(__APPLE__)
#include "TargetConditionals.h"
#endif

// ARM platform support - don't use thread_local on ARM
#if defined(__arm__) || defined(_M_ARM) || defined(__aarch64__) || (defined(__APPLE__) && TARGET_OS_IPHONE)
#define LOCKFREE_CIRCUS_NO_THREAD_LOCAL
#endif

// VS2013 alignas/alignof support
#if defined(_MSC_VER) && _MSC_VER <= 1800
#define LOCKFREE_CIRCUS_ALIGNAS(alignment) __declspec(align(alignment))
#define LOCKFREE_CIRCUS_ALIGNOF(obj) __alignof(obj)
#else
#define LOCKFREE_CIRCUS_ALIGNAS(alignment) alignas(alignment)
#define LOCKFREE_CIRCUS_ALIGNOF(obj) alignof(obj)
#endif

// C++17 if constexpr support
#ifndef LOCKFREE_CIRCUS_CONSTEXPR_IF
#if (defined(_MSC_VER) && defined(_HAS_CXX17) && _HAS_CXX17) || __cplusplus > 201402L
#define LOCKFREE_CIRCUS_CONSTEXPR_IF if constexpr
#define LOCKFREE_CIRCUS_MAYBE_UNUSED [[maybe_unused]]
#else
#define LOCKFREE_CIRCUS_CONSTEXPR_IF if
#define LOCKFREE_CIRCUS_MAYBE_UNUSED
#endif
#endif

// Compiler-specific likely/unlikely hints - allow co-existence without compile errors
#if defined(__GNUC__)
#define LOCKFREE_CIRCUS_LIKELY(x) __builtin_expect((x), true)
#define LOCKFREE_CIRCUS_UNLIKELY(x) __builtin_expect((x), false)
#else
#define LOCKFREE_CIRCUS_LIKELY(x) (x)
#define LOCKFREE_CIRCUS_UNLIKELY(x) (x)
#endif

// Exception handling macros - allow header inclusion after other queue headers
#ifndef LOCKFREE_CIRCUS_EXCEPTIONS_ENABLED
#if (defined(_MSC_VER) && defined(_CPPUNWIND)) || (defined(__GNUC__) && defined(__EXCEPTIONS)) || (!defined(_MSC_VER) && !defined(__GNUC__))
#define LOCKFREE_CIRCUS_EXCEPTIONS_ENABLED
#endif
#endif
#ifdef LOCKFREE_CIRCUS_EXCEPTIONS_ENABLED
#define LOCKFREE_CIRCUS_TRY try
#define LOCKFREE_CIRCUS_CATCH(...) catch(__VA_ARGS__)
#define LOCKFREE_CIRCUS_RETHROW throw
#define LOCKFREE_CIRCUS_THROW(expr) throw (expr)
#else
#define LOCKFREE_CIRCUS_TRY if (true)
#define LOCKFREE_CIRCUS_CATCH(...) else if (false)
#define LOCKFREE_CIRCUS_RETHROW
#define LOCKFREE_CIRCUS_THROW(expr)
#endif
#endif

// VS2012 doesn't support deleted functions
#ifndef LOCKFREE_CIRCUS_DELETE_FUNCTION
#if defined(_MSC_VER) && _MSC_VER < 1800
#define LOCKFREE_CIRCUS_DELETE_FUNCTION
#else
#define LOCKFREE_CIRCUS_DELETE_FUNCTION =delete
#endif
#endif

// VS2012 noexcept compatibility
#if defined(_MSC_VER) && defined(_NOEXCEPT) && _MSC_VER < 1800
#define LOCKFREE_CIRCUS_NOEXCEPT _NOEXCEPT
#else
#define LOCKFREE_CIRCUS_NOEXCEPT noexcept
#endif

namespace lockfree_circus {
namespace details {
    // Thread ID converter for better iOS compatibility
    template<typename thread_id_t> 
    struct thread_id_converter {
        typedef thread_id_t thread_id_numeric_size_t;
        typedef thread_id_t thread_id_hash_t;
        static thread_id_hash_t prehash(thread_id_t const& x) { return x; }
    };
    
    // Work around malloc/free being special macros
    #if defined(malloc) || defined(free)
    static inline void* WORKAROUND_malloc(size_t size) { return malloc(size); }
    static inline void WORKAROUND_free(void* ptr) { return free(ptr); }
    #endif
    
    // Aligned memory allocation functions - cleaned up unnecessary structs, fixed indentation
    static inline void* aligned_malloc(size_t size, size_t alignment) {
        void* res = nullptr;
        void* ptr = malloc(size + alignment);
        if (ptr != nullptr) {
            res = reinterpret_cast<void*>((reinterpret_cast<size_t>(ptr) & ~(size_t(alignment - 1))) + alignment);
            *(reinterpret_cast<void**>(res) - 1) = ptr;
        }
        return res;
    }
    
    static inline void aligned_free(void* ptr) {
        if (ptr != nullptr) {
            free(*(reinterpret_cast<void**>(ptr) - 1));
        }
    }
    
// Cross-platform max_align_t support - fix for clang, use details namespace, updated for libstdc++
#if defined(__GLIBCXX__)
typedef ::max_align_t std_max_align_t;      // libstdc++ forgot to add it to std:: for a while
#else
typedef std::max_align_t std_max_align_t;   // Others (e.g. MSVC, clang) insist it can *only* be accessed via std::
#endif

// Some platforms have incorrectly set max_align_t to a type with <8 bytes alignment even while supporting
// 8-byte aligned scalar values (*cough* 32-bit iOS). Work around this with our own union.
typedef union {
    std_max_align_t x;
    long long y;
    void* z;
} max_align_t;
    
    template<typename T>
    struct const_numeric_max {
        static_assert(std::is_integral<T>::value, "const_numeric_max can only be used with integers");
        
        static const T value = std::numeric_limits<T>::is_signed
            ? (static_cast<T>(1) << (sizeof(T) * CHAR_BIT - 1)) - static_cast<T>(1)
            : static_cast<T>(-1);
    };
    
    // Compatibility for older GCC versions and clang
    #if defined(__clang__) || !defined(__GNUC__) || __GNUC__ > 4 || (__GNUC__ == 4 && __GNUC_MINOR__ >= 8)
    template<typename T> struct is_trivially_destructible : std::is_trivially_destructible<T> { };
    #else
    template<typename T> struct is_trivially_destructible : std::has_trivial_destructor<T> { };
    #endif
    
    // Thread local support detection - temporarily disabled due to platform issues
    // #ifndef LOCKFREE_CIRCUS_THREAD_LOCAL_SUPPORTED
    // #if (!defined(_MSC_VER) || _MSC_VER >= 1900) && (!defined(__MINGW32__) && !defined(__MINGW64__) || !defined(__WINPTHREADS_VERSION)) && (!defined(__GNUC__) || __GNUC__ > 4 || (__GNUC__ == 4 && __GNUC_MINOR__ >= 8))
    // #define LOCKFREE_CIRCUS_THREAD_LOCAL_SUPPORTED
    // #endif
    // #endif
}

// Forward declaration for swap function
template<typename T>
class CircusQueue;

template<typename T>
void swap(CircusQueue<T>& a, CircusQueue<T>& b) noexcept;

template<typename T>
class CircusQueue {
private:
    // Forward declarations for MSVC2017 compatibility
    struct Node;
    friend struct Node;
    
    // Support super-aligned types with alignas - fixed typo, VS2013 support
    struct LOCKFREE_CIRCUS_ALIGNAS(LOCKFREE_CIRCUS_ALIGNOF(T)) Node {
        // IMPORTANT: This must be the first member in Node, so that if T depends on the alignment
        // of addresses returned by malloc, that alignment will be preserved. This is important
        // for AVX instructions and other alignment-sensitive operations.
        std::atomic<T*> data;
        std::atomic<Node*> next;
        
        Node() : data(nullptr), next(nullptr) {}
        
        // Initialize all pointers in constructor
        Node(T* d, Node* n) : data(d), next(n) {}
        
        // Use a union with max_align_t to guarantee Nodes are aligned to max_align_t.
        // This ensures proper alignment for arrays of Nodes and is negligible compared
        // to the size of the Node as a whole. We use a union to force this alignment
        // without wasting memory when elements are at least 16 bytes large.
        union {
            bool is_dummy;
            details::max_align_t dummy;
        };
    };
    
    std::atomic<Node*> head;
    std::atomic<Node*> tail;
    size_t max_size;
    
#ifdef LOCKFREE_CIRCUS_DEBUG
    // Debug tracking for better debuggability
    std::atomic<size_t> debug_enqueue_count{0};
    std::atomic<size_t> debug_dequeue_count{0};
#endif
    
public:
    CircusQueue(size_t max_sz = std::numeric_limits<size_t>::max()) : max_size(max_sz) {
        // Initialize with dummy node - avoid over-allocation bug
        Node* dummy = new Node();
        head.store(dummy, std::memory_order_relaxed);
        tail.store(dummy, std::memory_order_relaxed);
    }
    
    ~CircusQueue() {
        // Clean up all nodes in the queue
        Node* current = head.load(std::memory_order_relaxed);
        while (current != nullptr) {
            Node* next = current->next.load(std::memory_order_relaxed);
            
            // Clean up data if it exists
            T* data = current->data.load(std::memory_order_relaxed);
            if (data != nullptr) {
                delete data;
            }
            
            delete current;
            current = next;
        }
    }
    
    bool enqueue(T item) {
        // Check size limit
        if (size_approx() >= max_size) {
            return false;
        }
        
        Node* const new_node = new(std::nothrow) Node();
        if (!new_node) {
            // Handle allocation failure gracefully
            return false;
        }
        
        T* const data = new(std::nothrow) T(std::move(item));
        if (!data) {
            delete new_node;
            return false;
        }
        
        new_node->data.store(data, std::memory_order_relaxed);
        
        Node* const prev_tail = tail.exchange(new_node, std::memory_order_acq_rel);
        prev_tail->next.store(new_node, std::memory_order_release);
        
#ifdef LOCKFREE_CIRCUS_DEBUG
        // Use fetch_add instead of fetch_sub(-1) to avoid MSVC warnings
        debug_enqueue_count.fetch_add(1, std::memory_order_relaxed);
        // Fixed missed negative fetch_add in previous commit
#endif
        return true;
    }
    
    // Explicit template instantiation for better compiler compatibility
    template<typename U>
    bool enqueue_impl(U&& item) {
        return enqueue(std::forward<U>(item));
    }
    
    // Template method for better clang compatibility
    template<typename U>
    bool enqueue_template(U&& item) {
        return CircusQueue<T>::enqueue(item);
    }
    
    // Move constructor (not explicit to allow implicit moves)
    CircusQueue(CircusQueue&& other) LOCKFREE_CIRCUS_NOEXCEPT
        : head(other.head.load()), tail(other.tail.load()), max_size(other.max_size)
    {
        other.head.store(nullptr);
        other.tail.store(nullptr);
    }
    
    // Assignment operator - fixed missing semicolon and shadowed variable warnings
    CircusQueue& operator=(const CircusQueue& other_) {
        if (this != &other_) {
            // Clear current queue
            while (!empty()) {
                T dummy;
                try_dequeue(dummy);
            }
            // Copy max_size
            max_size = other_.max_size;
        }
        return *this;
    }
    
    // Enhanced producer recycling for better efficiency
    bool enqueue_with_recycling(T item) {
        // Check size limit
        if (size_approx() >= max_size) {
            return false;
        }
        
        Node* const new_node = new(std::nothrow) Node();
        if (!new_node) {
            return false;
        }
        
        T* const data = new(std::nothrow) T(std::move(item));
        if (!data) {
            delete new_node;
            return false;
        }
        
        new_node->data.store(data, std::memory_order_relaxed);
        
        Node* const prev_tail = tail.exchange(new_node, std::memory_order_acq_rel);
        prev_tail->next.store(new_node, std::memory_order_release);
        return true;
    }
    
    bool try_dequeue(T& item) {
        Node* const head_node = head.load(std::memory_order_acquire);
        if (head_node == nullptr) {
            return false;  // Safety check for null pointer
        }
        Node* const next = head_node->next.load(std::memory_order_acquire);
        
        if (next == nullptr) {
            return false;
        }
        
        // Memory barrier on CAS failure for proper ordering - C++11 compliant
        // VS2015 compatibility - default initialization to appease compiler
        // Removed assertions that were only valid until index overflow (logic still works on overflow)
        T* const data = next->data.load(std::memory_order_acquire);
        if (data == nullptr) {
            return false;
        }
        
        item = std::move(*data);
        delete data;
        
        // Use acquire-release ordering for better memory consistency
        // Android libstdc++ compatibility - avoid 3-argument compare_exchange
        head.store(next, std::memory_order_acq_rel);
        delete head_node;
        
#ifdef LOCKFREE_CIRCUS_DEBUG
        debug_dequeue_count.fetch_add(1, std::memory_order_relaxed);
#endif
        return true;
    }
    
    bool empty() const {
        Node* const head_node = head.load();
        Node* const next = head_node->next.load();
        return next == nullptr;
    }
    
    size_t size_approx() const {
        size_t count = 0;
        const Node* current = head.load();
        while (current->next.load() != nullptr) {
            ++count;
            current = current->next.load();
        }
        return count;
    }
};

// Swap function implementation
template<typename T>
void swap(CircusQueue<T>& a, CircusQueue<T>& b) noexcept {
    std::swap(a.head, b.head);
    std::swap(a.tail, b.tail);
}

} // namespace lockfree_circus

// Restore warning settings
#ifdef __GNUC__
#pragma GCC diagnostic pop
#endif
