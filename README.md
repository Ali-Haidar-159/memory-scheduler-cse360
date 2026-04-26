# Memory Access Scheduler Simulator

## Overview

This project is a C-based simulation of a **Memory Access Scheduler** designed to demonstrate how scheduling policies affect DRAM memory performance.

Modern computer systems face a major performance bottleneck known as the **Memory Wall Problem**, where the CPU operates much faster than main memory access. Efficient memory scheduling helps reduce this gap by improving latency and bandwidth.

This simulator implements and compares two scheduling algorithms:

* **FCFS (First-Come First-Served)**
* **Row-Locality Optimized Scheduler**

The goal is to show how intelligent scheduling improves performance by increasing **row buffer hits** and reducing **memory access latency**.

---

## Project Objectives

* Maximize memory bandwidth
* Minimize average access latency
* Improve DRAM row buffer hit rate
* Compare scheduling algorithm performance
* Demonstrate practical concepts of Computer Architecture and System Programming

---

## DRAM Row Buffer Concept

DRAM stores data in rows.

When a memory address is accessed:

* Its corresponding row is loaded into the **Row Buffer**
* Future accesses to the same row become much faster

### Access Types

| Access Type |    Latency | Description                            |
| ----------- | ---------: | -------------------------------------- |
| Row Hit     |  10 cycles | Requested row already exists in buffer |
| Row Miss    | 100 cycles | New row must be loaded                 |

Efficient scheduling tries to maximize **Row Hits**.

---

## Memory Configuration

| Parameter         |      Value |
| ----------------- | ---------: |
| Total Memory Size | 1024 bytes |
| Row Size          |   64 bytes |
| Number of Rows    |         16 |
| Row Hit Latency   |  10 cycles |
| Row Miss Latency  | 100 cycles |
| Maximum Requests  |        100 |

---

## Scheduling Algorithms

## 1. FCFS (First-Come First-Served)

Requests are served strictly based on arrival order.

### Advantages

* Simple to implement
* No starvation

### Limitations

* Ignores row locality
* Produces more row misses
* Higher average latency

---

## 2. Row-Locality Optimized Scheduler

This scheduler prioritizes requests that match the currently open DRAM row.

### Selection Strategy

1. Search for a request that produces a **Row Hit**
2. If none exists, select the earliest arrived request

### Advantages

* Higher row hit rate
* Lower average latency
* Improved bandwidth

---

## Data Structures

### Request Structure

Stores:

* Request ID
* Memory address
* Request type (READ / WRITE)
* Arrival time
* Finish time
* Latency
* Data value

### Queue Structure

Stores:

* Pending requests array
* Request count
* Next request ID

### Statistics Structure

Stores:

* Total requests
* Average latency
* Row hits
* Row misses
* Bandwidth

---

## Main Functions

| Function            | Purpose                             |
| ------------------- | ----------------------------------- |
| `init_memory()`     | Initializes simulated memory        |
| `queue_init()`      | Initializes request queue           |
| `queue_add()`       | Adds a new request to queue         |
| `get_row()`         | Calculates row number from address  |
| `do_access()`       | Simulates memory access and latency |
| `sched_fcfs()`      | Executes FCFS scheduling            |
| `sched_optimized()` | Executes optimized scheduling       |
| `calc_stats()`      | Calculates performance statistics   |
| `load_demo()`       | Generates sample requests           |
| `main()`            | Runs complete simulation            |

---

## Compilation and Execution

### Compile

```bash
gcc -Wall -Wextra -o memory_scheduler memory_scheduler.c
```

### Run

```bash
./memory_scheduler
```

---

## Program Output

The simulator displays:

1. Incoming request list
2. FCFS scheduling results
3. Optimized scheduling results
4. Final performance comparison table

---

## Experimental Results

### Sample Test with 10 Requests

| Metric                   |  FCFS | Optimized |
| ------------------------ | ----: | --------: |
| Average Latency (cycles) | 73.00 |     46.00 |
| Row Hits                 |     3 |         6 |
| Row Misses               |     7 |         4 |
| Bandwidth (req/Kcyc)     | 13.70 |     21.74 |

### Performance Improvement

* **Latency Improvement:** 37%
* **Bandwidth Improvement:** 58.7%

These results clearly show that the optimized scheduler significantly outperforms FCFS by utilizing row buffer locality.

---

## Real-World Relevance

Modern memory controllers in DDR4/DDR5 systems use more advanced scheduling algorithms such as:

* FR-FCFS (First-Ready First-Come First-Served)
* PAR-BS (Parallelism-Aware Batch Scheduling)

This project provides a simplified educational implementation of those concepts.

---

## Technologies Used

* Language: C (ANSI C99)
* Concepts: Computer Architecture, System Programming, DRAM Scheduling
* Compiler: GCC

---

## Conclusion

This project demonstrates that intelligent memory scheduling can significantly improve system performance.

By prioritizing row-local requests, the optimized scheduler reduces latency, increases row hits, and improves bandwidth compared to traditional FCFS scheduling.

It serves as a strong academic project for:

* Computer Architecture
  n- Operating Systems
* System Programming
* Performance Analysis

---

## Author

Project developed for academic purposes in the subject of **System Programming / Computer Architecture**.
