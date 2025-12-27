# Concurrent Bakery Simulator

A sophisticated multi-threaded system that models resource contention and synchronization in a bakery environment with multiple customers and chefs competing for shared resources. This project demonstrates deep understanding of operating systems concepts, concurrent programming paradigms, and thread-safe system design.

## Project Overview

This discrete-event simulation implements a concurrent system where customers and chefs operate as independent threads, interacting through carefully synchronized shared resources. The implementation addresses fundamental challenges in concurrent programming including race conditions, deadlock avoidance, and resource starvation while maintaining temporal consistency across all events.

The system enforces realistic operational constraints and timing requirements, providing a practical demonstration of synchronization primitives and concurrent algorithm design applicable to production distributed systems.

## Core Technical Features

**Multi-threaded Architecture**  
Implements concurrent execution using POSIX threads (pthreads) with proper thread lifecycle management, demonstrating proficiency in parallel programming and thread coordination.

**Thread Synchronization**  
Utilizes mutexes and condition variables to ensure atomic operations on shared state, preventing race conditions and maintaining data consistency across concurrent operations.

**Resource Management**  
Manages constrained resources (25-customer capacity, 4 sofa seats, 4 chefs) with fair allocation algorithms and proper resource lifecycle tracking.

**Event-Driven Design**  
Implements time-based event processing with precise temporal constraints, ensuring deterministic behavior despite concurrent execution.

**Custom Data Structures**  
Includes hand-coded queue implementation for managing customer state transitions (standing, seated, paid) with O(1) enqueue and dequeue operations.

**Deterministic Logging System**  
Custom deferred logging mechanism maintains chronological event ordering despite non-deterministic thread scheduling, essential for debugging concurrent systems.

## Concurrency Challenges Addressed

**Mutual Exclusion**  
Prevents race conditions through strategic use of mutexes, ensuring atomic access to critical sections including bakery capacity counters, chef availability, and customer queues.

**Deadlock Avoidance**  
Implements careful lock ordering and resource acquisition protocols to prevent circular wait conditions. All resources follow a consistent acquisition hierarchy.

**Starvation Prevention**  
Fair queuing mechanisms ensure bounded waiting time for all customers. FIFO ordering guarantees eventual service regardless of arrival patterns.

**Temporal Correctness**  
Custom event buffer system resolves timing conflicts between concurrent operations, maintaining strict temporal ordering in the output stream.

## System Specification

### Operational Constraints
- Customer operations (enter, sit, request, pay): 1 second each
- Chef operations (bake cake, accept payment): 2 seconds each
- Maximum bakery capacity: 25 customers
- Sofa seating capacity: 4 customers
- Available staff: 4 chefs for concurrent service
- Overflow policy: Customers arriving at full capacity are turned away

### Input Specification
Customer arrivals provided via standard input with format `timestamp customer_id`. Arrivals must be pre-sorted by timestamp; simultaneous arrivals are supported.

## Technical Implementation

**Language:** C  
**Concurrency Model:** POSIX Threads (pthreads)  
**Synchronization:** Mutexes, Condition Variables  
**Compilation:** GCC/Clang with pthread support  
**Platform:** Unix-like systems (Linux, macOS)

## Build Instructions

```bash
# Compile with pthread support
gcc -pthread -Wall -O2 -o bakery_simulator bakery_thread.c

# Execute with CLI input
./bakery_simulator


## Key Competencies Demonstrated

**Operating Systems**  
Process synchronization, resource allocation algorithms, critical section management, thread scheduling awareness.

**Concurrent Programming**  
Race condition prevention, deadlock-free design, thread-safe data structure implementation, condition variable usage patterns.

**Algorithm Design**  
Event-driven simulation, discrete-event system modeling, priority-based scheduling, queue management algorithms.

**System Architecture**  
Modular design with clear separation of concerns, scalable resource management, maintainable concurrent code structure.

**Software Engineering**  
Defensive programming practices, comprehensive state management, deterministic testing strategies for concurrent systems.

## Applications and Extensions

This codebase serves as a foundation for understanding:
- Producer-consumer synchronization patterns in distributed systems
- Thread pool implementations for web servers
- Task scheduling algorithms in operating systems
- Resource management in database transaction processing
- Event-driven architecture in high-throughput systems

## Implementation Details

**Action Serialization:** Customer and chef operations are mutually exclusive with enforced timing constraints to model realistic service delays.

**Pre-sorted Arrivals:** Input assumes chronological ordering of customer arrivals, reflecting typical event stream processing scenarios.

**Capacity Enforcement:** Hard limit on concurrent customers with immediate rejection and logging for capacity violations.

**Thread Safety Guarantees:** All shared state modifications are protected by appropriate synchronization primitives, ensuring linearizable consistency.

---

**Technical Stack:** C Programming • POSIX Threads • Mutex Synchronization • Condition Variables • Concurrent Algorithm Design • Resource Management • Event-Driven Systems • Queue Data Structures • Discrete-Event Simulation