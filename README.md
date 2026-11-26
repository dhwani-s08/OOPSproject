# ALF-EWG — C++ CIC-211 Project

A simulated backend for a mountainous-terrain landslide and flash-flood early-warning grid.

## Build

### g++
From the project root:

```bash
g++ -std=c++11 -Wall -Wextra -pedantic -Iinclude src/main.cpp src/ALF-EWG.cpp -o alf_ewg
./alf_ewg
```

### CMake

```bash
cmake -S . -B build
cmake --build build
./build/alf_ewg
```

The program creates `data/incidents.dat` containing fixed-layout binary incident records.

## Unit coverage

- **Unit I:** namespaces, inline risk functions, overloaded `computeHazardIndex`, reference arguments and return-by-reference, friend auditor.
- **Unit II:** encapsulated entities, const getters, static station and alert state, dynamic buffer with deep copy/destructor, `+`, `>`, `<<`, `>>`.
- **Unit III:** abstract base node, pure virtual functions, virtual-inheritance diamond, `PowerSubsystem` containership, `vector<BaseSensorNode*>` runtime dispatch.
- **Unit IV:** custom exceptions, binary `fstream` persistence, seek-based rollback, `vector`, `map`, `sort`, `for_each`, route-priority functor, custom stream manipulator.

## Important implementation note

This is an educational simulation. It does not connect to actual sensors, sirens, emergency services, or public warning infrastructure. Risk formulas and thresholds are illustrative and must not be used for real-world safety decisions.
