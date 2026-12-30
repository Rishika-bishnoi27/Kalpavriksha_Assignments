# Producer-Consumer Problem Using Multithreading in C

## About the Project
This project implements the Producer-Consumer problem using multithreading in C with the help of POSIX threads (pthreads).

In this program, producer threads take input elements and add them to a shared buffer, while consumer threads remove elements from the buffer and calculate their sum.

Multiple producers and consumers work at the same time. Mutexes and condition variables are used to make sure that all threads access the shared buffer safely without losing or processing any element more than once.

## Features
- Supports multiple producer and consumer threads.
- Uses a circular buffer with a fixed capacity.
- Uses a mutex to protect shared data.
- Uses condition variables to handle full and empty buffer conditions.
- Producers wait when the buffer is full.
- Consumers wait when the buffer is empty.
- Divides input elements among producer threads.
- Keeps track of the total number of consumed elements and their sum.
- Handles thread creation failures and releases allocated memory properly.

## How It Works
1. The program takes the total number of elements, number of producer threads, number of consumer threads, and buffer capacity as input.
2. It creates a shared circular buffer.
3. Input elements are divided among producer threads.
4. Producer threads insert their assigned elements into the buffer.
5. Consumer threads retrieve elements from the buffer and calculate their count and sum.
6. If the buffer becomes full, producers wait until space is available.
7. If the buffer becomes empty, consumers wait until new elements are available.
8. After all elements are consumed, the program combines the results from all consumer threads and displays the final count and sum.
9. Finally, all threads are joined and allocated resources are released.

## Synchronization Used
**1. Mutex (`pthread_mutex_t`)**
A mutex is used to protect the shared buffer and its related variables. It makes sure that only one thread can modify the shared data at a time.

**2. Condition Variables (`pthread_cond_t`)**
- `not_full`: Producers wait when the buffer is full.
- `not_empty`: Consumers wait when the buffer is empty.

**3. Circular Buffer**
The buffer uses `front`, `rear`, and `count` variables to keep track of stored elements. It reuses available positions instead of shifting elements after removal.

## Input Format
The first line contains four integers:

N P C S

- N = Total number of elements.
- P = Number of producer threads.
- C = Number of consumer threads.
- S = Buffer capacity.

The second line contains N positive integers.

## Example

**Input:**
```text
8 3 2 3
10 20 30 40 50 60 70 80
```

**Output:**
```text
Total elements consumed: 8
Sum of elements: 360
```

## Constraints
- Total elements: 1 to 100000
- Producer threads: 1 to 10
- Consumer threads: 1 to 10
- Buffer capacity: 1 to 1000
- All input elements must be positive integers.

## How to Compile and Run
Compile the program using GCC:
```bash
gcc producer_consumer.c -o producer_consumer -pthread
```

Run the program:
```bash
./producer_consumer
```

Enter the input when prompted.

## Technologies Used
- C Programming
- POSIX Threads (Pthreads)
- Mutex Locks
- Condition Variables
- Circular Buffer
- Multithreading

## Conclusion
This project helped me understand how multiple threads work together and how synchronization is important when they share common resources. It also gave me practical experience with mutexes, condition variables, and managing producer and consumer threads in C.