# FCFS CPU Process Scheduling Simulator

## About the Project

FCFS CPU Process Scheduling Simulator is a C program that simulates how an operating system manages processes using the First-Come-First-Serve (FCFS) CPU scheduling algorithm. It manages process execution, handles I/O operations, and tracks process states throughout the simulation.

The project uses HashMaps, linked-list queues, and event handling to manage processes and calculate turnaround and waiting times.

## Features

- Schedule processes in First-Come-First-Serve (FCFS) order.
- Simulate CPU execution tick by tick.
- Handle I/O blocking and execute I/O operations in parallel.
- Terminate running, ready, or waiting processes using the `KILL` command.
- Check process state and execution progress using the `STATUS` command.
- Display a tick-by-tick execution timeline.
- Calculate turnaround time and waiting time for each process.
- Validate user input and handle common errors.
- Release all dynamically allocated memory before program termination.

## Technologies Used

- C Programming Language
- FCFS CPU Scheduling Algorithm
- HashMap (Separate Chaining)
- Linked Lists
- Queue Data Structure
- Dynamic Memory Allocation
- Process State Management

## Process States

The simulator manages five process states:

- **NEW** – Process is created and waiting to enter the ready queue.
- **READY** – Process is waiting for CPU execution.
- **RUNNING** – Process is currently executing on the CPU.
- **WAITING** – Process is waiting for its I/O operation to complete.
- **TERMINATED** – Process has completed execution or has been killed.

## Scheduler Settings

| Component | Value |
|---|---|
| HashMap Size | 101 buckets |
| Maximum PID / Time Value | 100,000 |
| Maximum Process Name Length | 31 characters |
| Maximum Line Length | 255 characters |
| Process Arrival Time | 0 |

All processes arrive at time 0. Turnaround time equals finish time, and waiting time is calculated by subtracting CPU burst time from turnaround time.

## Input Commands

The program supports the following commands:

| Command | Description |
|---|---|
| `<name> <pid> <burst> <io_start> <io_duration>` | Add a new process |
| `KILL <pid> <kill_time>` | Terminate a process at a specified tick |
| `STATUS <pid> <time>` | Display process state and execution progress |

Use `-` or `0` for I/O start time and I/O duration when a process does not perform any I/O operation.

## How to Run

### 1. Compile the Program

```bash
gcc -std=c11 -Wall -Wextra -pedantic fcfs.c -o fcfs
```

### 2. Run the Program

```bash
./fcfs
```

### 3. Fast Testing Mode

Use `-DFAST_MODE` during compilation to skip `sleep(1)` and run the simulation faster.

```bash
gcc -std=c11 -Wall -Wextra -pedantic -DFAST_MODE fcfs.c -o fcfs
```

## Example Input

```text
server 201 12 5 3
db 202 6 - -
cache 203 7 3 2
KILL 201 4
STATUS 203 5
```

Press `Ctrl+D` on Linux/macOS or `Ctrl+Z` followed by `Enter` on Windows to signal the end of input and start the simulation.

## Data Structures Used

### HashMap (Chaining)

A HashMap with 101 buckets is used to store Process Control Blocks (PCBs) using their PIDs. It helps in fast process lookup and duplicate PID checking.

### Linked-List Queues

Linked lists are used to manage Ready, Waiting, and Terminated process queues while maintaining FIFO order.

### Event List

An event list stores scheduled `KILL` and `STATUS` commands and processes them at the beginning of each simulation tick.

### Dynamic Memory Allocation

Dynamic memory allocation is used to create process records, event nodes, and other required structures. All allocated memory is released before the program exits.

## Error Handling

The program handles common input errors, including:

- Duplicate or out-of-range PIDs.
- Zero or negative CPU burst times.
- Invalid I/O start times and durations.
- Non-numeric or out-of-range values.
- Process names or input lines exceeding the allowed length.
- `KILL` or `STATUS` commands targeting unknown PIDs.

## Objective

The main objective of this project is to understand how an operating system schedules processes, manages process states, handles I/O operations, and responds to runtime events using the FCFS scheduling algorithm.