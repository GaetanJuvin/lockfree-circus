# LockFree Circus Queue

A high-performance lock-free queue implementation for C++.

## Features

- Lock-free concurrent queue implementation
- Multi-producer, multi-consumer support
- C++11 compatible
- Header-only implementation
- Memory efficient design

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

// Check if empty
if (!queue.empty()) {
    // Queue has items
}
```

## API

- `enqueue(T item)` - Enqueue an item
- `bool try_dequeue(T& item)` - Try to dequeue an item, returns true if successful
- `bool empty()` - Check if queue is empty
- `size_t size_approx()` - Get approximate size of queue

## Thread Safety

This queue is designed to be used concurrently from multiple threads without external synchronization.
