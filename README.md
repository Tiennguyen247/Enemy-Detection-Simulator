# Enemy Detection Simulator

A console-based 2D enemy detection and state-machine simulator built in C++ as a foundational game AI learning project.

## Features

- 2D world coordinates (`Vector2`) and Euclidean distance range checks (`distance <= visionRange`).
- Axis-aligned bounding box (AABB) obstacles with line-segment intersection (slab method) to block line of sight.
- Clear detection outcomes (`Player detected`, `Player outside vision range`, `Line of sight blocked`).
- Enemy AI state machine (`IDLE`, `CHASING`, `SEARCHING`) with a configurable search timer.
- Interactive console menu with input validation and reset support.

## Architecture

- `Vector2`: Stores 2D coordinates and calculates Euclidean distance.
- `Obstacle`: Stores axis-aligned rectangle bounds (`minX, minY, maxX, maxY`) and checks segment intersection.
- `DetectionSystem` (`EvaluateDetection` & `DetectionResult`): Evaluates range and obstacles to produce a detection decision and reason.
- `Enemy`: Tracks position, vision range, AI state, and search timer transitions.
- `Simulation`: Manages the interactive loop, input validation, obstacles, and reset.

## Build and Run (Windows 64-bit)

```powershell
g++ -std=c++11 -Wall -Wextra src\main.cpp -o simulator.exe
.\simulator.exe
```
