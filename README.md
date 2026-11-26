# ALF-EWG — Autonomous Landslide & Flash-Flood Early Warning Grid

A C++ based simulation of an autonomous early-warning backend designed for landslide and flash-flood monitoring in vulnerable mountainous regions.

The system simulates sensor telemetry collection, hazard assessment, regional alert dispatch, evacuation route prioritization, and persistent incident logging.

## Overview

ALF-EWG models a centralized disaster-monitoring system that processes telemetry from multiple sensor stations. It evaluates environmental risk indicators and classifies hazard levels to simulate early-warning alerts.

The project demonstrates core Object-Oriented Programming, memory management, inheritance, polymorphism, exception handling, STL, and file handling concepts using standard C++.

## Features

- **Sensor Telemetry Simulation:** Processes rainfall, slope angle, soil saturation, vibration frequency, and river-level readings.
- **Hazard Assessment:** Calculates risk indices using overloaded functions and inline mathematical operations.
- **Dynamic Memory Management:** Implements dynamically allocated telemetry buffers with deep copy semantics.
- **Hybrid Sensor Architecture:** Uses abstract classes and virtual inheritance to model autonomous sensor nodes.
- **Runtime Polymorphism:** Performs sensor sweeps through base-class pointers.
- **Alert Dispatch Simulation:** Classifies hazard levels and simulates regional siren activation.
- **Evacuation Route Prioritization:** Uses STL containers, algorithms, and custom functors.
- **Binary Persistence:** Stores incident records using file streams.

## Project Structure

```text
ALF-EWG/
│
├── include/
│   └── ALF-EWG.hpp
│
├── src/
│   ├── main.cpp
│   └── ALF-EWG.cpp
│
├── data/
│   └── incidents.dat
│
├── CMakeLists.txt
├── README.md
└── sample_output.txt
```

## Technologies & Concepts

- Language: C++
- Standard: C++11
- Build systems: g++ / CMake
- Libraries: Standard Template Library (STL)
- Persistence: Binary file handling

## CIC-211 Syllabus Coverage

| Unit | Concepts Implemented |
|---|---|
| Unit I | Namespaces, inline functions, function overloading, call and return by reference, friend classes |
| Unit II | Encapsulation, const correctness, static members, dynamic constructors, deep copy constructors, destructors, operator overloading |
| Unit III | Abstract classes, pure virtual functions, virtual inheritance, diamond problem resolution, containership, runtime polymorphism |
| Unit IV | Custom exceptions, binary file streams, transactional rollback, STL containers, algorithms, custom functors, stream manipulators |

## Build & Run

### Using g++

Compile from the project root:

```bash
g++ -std=c++11 -Wall -Wextra -pedantic -Iinclude src/main.cpp src/ALF-EWG.cpp -o alf_ewg
```

Run the executable:

```bash
./alf_ewg
```

On Windows:

```bash
.\alf_ewg.exe
```

### Using CMake

```bash
cmake -S . -B build
cmake --build build
```

Run:

```bash
./build/alf_ewg
```

On Windows, the executable may be located at:

```bash
.\build\Debug\alf_ewg.exe
```

## Data Persistence

The application generates `data/incidents.dat`, a binary file containing serialized emergency incident records.

The persistence module demonstrates file positioning, stream operations, and rollback handling for failed writes.

## Future Improvements

- Integration with real-time IoT sensor feeds.
- Geographic visualization of sensor stations.
- More advanced hazard prediction models.
- Network-based alert communication.
- Improved incident integrity verification and recovery.

## Disclaimer

This project is an educational simulation developed for demonstrating C++ programming concepts under the CIC-211 syllabus.

It does not connect to actual sensors, sirens, emergency services, or public warning infrastructure. Its hazard formulas and thresholds are illustrative and must not be used for real-world disaster prediction or safety decisions.
