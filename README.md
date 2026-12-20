# CPU Scheduling Simulator

### CSE323.6 — Operating Systems Design

## Project Overview

A multithreaded CPU scheduling simulator developed in C using the Windows API. This project demonstrates fundamental operating system concepts, including process creation, multithreading, thread synchronization, and CPU scheduling.

The simulator executes three scheduling algorithms using separate worker threads and compares their performance.

## Key Features

- First Come First Served (FCFS)
- Non-preemptive Shortest Job First (SJF)
- Round Robin (RR) with a time quantum of 2
- Parent and child process creation
- Three independent scheduling threads
- Thread synchronization using Critical Sections
- Text-based Gantt charts
- Waiting time and turnaround time calculation
- Automatic algorithm performance comparison
- CPU idle time handling
- User input validation
- Support for up to 10 simulated processes

## System Architecture

```mermaid
flowchart TD
    A[Parent Process] --> B[Child Process]
    B --> C[User Input]
    C --> D[FCFS Thread]
    C --> E[SJF Thread]
    C --> F[Round Robin Thread]
    D --> G[Synchronized Results]
    E --> G
    F --> G
    G --> H[Performance Comparison]
```

## Technologies Used

| Technology | Purpose |
|---|---|
| C | Core programming language |
| Windows API | Process and thread management |
| Code::Blocks | Development environment |
| GitHub | Version control and documentation |

## Technical Skills Demonstrated

- C programming and structured problem-solving
- Process creation using CreateProcessA()
- Multithreading using CreateThread()
- Thread synchronization using Critical Sections
- Circular queue implementation
- CPU scheduling algorithm implementation
- Resource management and input validation
- Performance analysis

## How to Run

1. Download or clone this repository.
2. Open CPU_Scheduler.cbp in Code::Blocks on Windows.
3. Press F9 to build and run.
4. Enter the number of processes.
5. Enter arrival and burst times for each process.
6. Observe the Gantt charts and performance comparison.

## Performance Metrics

- Turnaround Time = Completion Time - Arrival Time
- Waiting Time = Turnaround Time - Burst Time

The simulator identifies the algorithm with the lowest average waiting time for the given workload.

## Video Demonstration

## Video Demonstration

The following video demonstrates the project architecture, CPU scheduling algorithms, live execution, Gantt charts and performance comparison.

[Download and Watch Project Demonstration (MP4)](https://github.com/Tyb-glitch/CPU-Scheduling-Simulator/releases/download/v1.0.0/CSE323_Project_Recording.mp4)

The original high-quality video is available through GitHub Releases.

## Learning Outcomes

This project helped me develop a practical understanding of CPU scheduling, process management, concurrent programming, synchronization, and algorithm performance evaluation.

## Academic Project

Course: CSE323.6 — Operating Systems Design

Developed for academic and educational purposes.
