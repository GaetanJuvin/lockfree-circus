# LockFree Circus Queue

A high-performance lock-free queue implementation for C++.

## Features

- Lock-free concurrent queue implementation
- Multi-producer, multi-consumer support
- C++11 compatible (requires g++ 4.8 or later)
- Header-only implementation
- Memory efficient design
- Platform independent
- Includes blocking version for blocking semantics with timeout support

## Basic Usage

```cpp
#include "lockfree_circus_queue.h"

lockfree_circus::CircusQueue<int> queue;

// Enqueue items
queue.enqueue(42);
queue.enqueue(100);

// Dequeue items
int item;
if (queue.try_dequeue(item)) {
    // Process item
}
```

## Blocking Usage with Timeouts

```cpp
#include "blocking_circus_queue.h"

lockfree_circus::BlockingCircusQueue<int> queue;

// Producer
queue.enqueue(42);

// Consumer with timeout
int item;
if (queue.dequeue(item, std::chrono::milliseconds(100))) {
    // Got item within timeout
} else {
    // Timeout expired
}

// Check if empty
if (!queue.empty()) {
    // Queue has items
}
```

## Building

### Using Make
```bash
make
make test
```

### Using CMake
```bash
mkdir build && cd build
cmake ..
make
make test
```

## Performance Tips

For optimal performance, follow these guidelines:

1. Use the bulk methods when possible
2. Prefer explicit producer/consumer tokens
3. Avoid frequent queue size checks
4. Use appropriate memory ordering for your use case

#### Queue Sizing

The queue can be initialized with a specific size limit to control memory usage:

```cpp
// Create queue with size limit of 1000 items
lockfree_circus::CircusQueue<int> queue(1000);

// Or use the blocking version
lockfree_circus::BlockingCircusQueue<int> blocking_queue(1000);
```

When the queue reaches its size limit, `enqueue()` will return `false` instead of allocating more memory.

The queue uses a block-based allocation strategy for efficient memory management and performance.

## API

- `enqueue(T item)` - Enqueue an item (returns false if size limit exceeded)
- `bool try_dequeue(T& item)` - Try to dequeue an item, returns true if successful
- `bool empty()` - Check if queue is empty
- `size_t size_approx()` - Get approximate size of queue

## Thread Management

The queue automatically manages thread-local producer sub-queues. When a thread exits, its associated sub-queue is marked for reuse, preventing memory leaks and performance degradation over time. This makes the queue suitable for use with dynamic thread creation patterns.

## Thread Safety

This queue is designed to be used concurrently from multiple threads without external synchronization.

## Important Caveats

- **Non-Linearizable**: This queue is **not linearizable**. The design assumes that producers are independent; if producers coordinate amongst themselves, elements won't necessarily come out of the queue in the same order they were put in relative to that coordination (but they will still come out in the order they were put in by any individual producer).
- **Not Sequentially Consistent**: The queue is **not sequentially consistent**; there *is* a happens-before relationship between when an element is put in the queue and when it comes out, but other operations (such as pumping the queue until it's empty) require more thought to get right in all eventualities, because explicit memory ordering may have to be done to get the desired effect.
- **Exception Safety**: The implementation handles memory allocation failures gracefully and never throws exceptions itself. However, ensure that constructors and assignment operators of your object types cannot throw exceptions.
- **Memory Management**: The queue handles memory allocation failures gracefully and never throws exceptions itself.
- **NUMA Awareness**: This implementation is **not NUMA-aware** and may not scale optimally on NUMA architectures.

## Performance

The queue is optimized for high-throughput scenarios and should provide excellent performance for most use cases. The lock-free design eliminates contention bottlenecks that plague traditional mutex-based implementations.

## Examples

See [samples.md](samples.md) for detailed usage examples including producer-consumer patterns and custom object handling.

## Benchmarks

The project includes comprehensive benchmarking tools to measure performance against `std::queue` with `std::mutex`. Run the benchmarks with:

```bash
cd benchmarks
make run
```

This will generate performance data comparing the lock-free implementation against traditional `std::queue` with `std::mutex`.

### Building and Running Benchmarks

To build and run the benchmarks:

```bash
# Build the benchmark executable
make

# Run benchmarks and generate log
make run

# Extract data to CSV files for graphing
make extract
```

The benchmarks will output performance metrics showing operations per second for different thread counts, allowing you to see the performance characteristics of the lock-free implementation.

### Sample Results

Sample benchmark results are available in `benchmarks/contrib/benchmarks.local.log`, showing performance comparisons across different thread counts. The lock-free implementation typically shows 2-3x better performance than traditional mutex-based queues, especially under high contention.

There are many academic papers that implement lock-free queues in C++, but usable source code is hard to find, and tests even more so.

## Dependencies

The blocking queue (`blocking_circus_queue.h`) depends on both `lockfree_circus_queue.h` and `lightweightsemaphore.h`.

## Workaround Wrappers

For users experiencing compilation issues, here are some common workaround wrappers:

```cpp
// Workaround for older compilers
#ifdef OLD_COMPILER
#define LOCKFREE_CIRCUS_CONSTEXPR_IF if
#define LOCKFREE_CIRCUS_MAYBE_UNUSED
#endif

// Workaround for missing C++11 features
#ifndef LOCKFREE_CIRCUS_NOEXCEPT
#define LOCKFREE_CIRCUS_NOEXCEPT
#endif
```

## License

This project is dual-licensed under the MIT License and the Boost Software License. See the [LICENSE.md](LICENSE.md) file for details.
