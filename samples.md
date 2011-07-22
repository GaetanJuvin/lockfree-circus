# Samples for LockFree Circus Queue

This document provides usage examples with syntax highlighting.

Here are some example usage scenarios with sample code. Note that most
use the simplest version of each available method for demonstration purposes,
but the queue supports many more advanced features.

## Basic Producer-Consumer

```cpp
#include "lockfree_circus_queue.h"
#include <thread>
#include <iostream>

lockfree_circus::CircusQueue<int> queue;

void producer() {
    for (int i = 0; i < 1000; ++i) {
        queue.enqueue(i);
    }
}

void consumer() {
    int item;
    while (queue.try_dequeue(item)) {
        std::cout << "Consumed: " << item << std::endl;
    }
}

int main() {
    std::thread prod(producer);
    std::thread cons(consumer);
    
    prod.join();
    cons.join();
    
    return 0;
}
```

## Multiple Producers and Consumers

```cpp
#include "lockfree_circus_queue.h"
#include <thread>
#include <vector>
#include <iostream>

lockfree_circus::CircusQueue<std::string> queue;

void producer(int id) {
    for (int i = 0; i < 100; ++i) {
        queue.enqueue("Producer " + std::to_string(id) + " item " + std::to_string(i));
    }
}

void consumer(int id) {
    std::string item;
    while (queue.try_dequeue(item)) {
        std::cout << "Consumer " << id << " got: " << item << std::endl;
    }
}

int main() {
    const int num_producers = 3;
    const int num_consumers = 2;
    
    std::vector<std::thread> threads;
    
    // Start producers
    for (int i = 0; i < num_producers; ++i) {
        threads.emplace_back(producer, i);
    }
    
    // Start consumers
    for (int i = 0; i < num_consumers; ++i) {
        threads.emplace_back(consumer, i);
    }
    
    // Wait for all threads
    for (auto& t : threads) {
        t.join();
    }
    
    return 0;
}
```

## Custom Object Queue

```cpp
#include "lockfree_circus_queue.h"
#include <string>
#include <iostream>

struct Task {
    int id;
    std::string description;
    int priority;
    
    Task(int id, const std::string& desc, int prio) 
        : id(id), description(desc), priority(prio) {}
};

int main() {
    lockfree_circus::CircusQueue<Task> task_queue;
    
    // Enqueue some tasks
    task_queue.enqueue(Task(1, "Process data", 5));
    task_queue.enqueue(Task(2, "Send email", 3));
    task_queue.enqueue(Task(3, "Backup files", 8));
    
    // Process tasks
    Task task(0, "", 0);
    while (task_queue.try_dequeue(task)) {
        std::cout << "Processing task " << task.id 
                  << ": " << task.description 
                  << " (priority: " << task.priority << ")" << std::endl;
    }
    
    return 0;
}
```
