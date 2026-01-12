# Waste Collection Routing Optimization System

A smart waste management system for Islamabad using custom graph algorithms and data structures. This system optimizes garbage collection routes using Dijkstra's algorithm, provides live truck tracking, and supports dynamic route replanning.

## Table of Contents
- [Overview](#overview)
- [Features](#features)
- [System Architecture](#system-architecture)
- [Installation](#installation)
- [Usage](#usage)
- [Data Files](#data-files)
- [Technical Details](#technical-details)
- [Project Structure](#project-structure)
- [Demo Credentials](#demo-credentials)
- [Screenshots](#screenshots)

## Overview

This project simulates a smart city waste collection system for Islamabad with IoT-connected garbage bins. The system uses real Google Maps data to optimize collection routes and provides real-time tracking of waste collection trucks.

**Key Highlights:**
- Real Islamabad locations (50 bins across 10 sectors)
- Custom implementations (MinHeap, Graph, Dijkstra's Algorithm)
- 3-day hourly bin fill level simulation
- 5 depots managing 5 trucks with driver assignments
- Live tracking and dynamic route updates
- Secure authentication with password masking

## Features

### Phase 1: Core Routing Optimization
- **User Authentication**
  - Controller and Driver login with password masking
  - User registration system
  - Role-based access control

- **Bin Data Management**
  - Hourly fill level monitoring (3-day simulation)
  - Time slot tracking (marks used data)
  - Customizable fill threshold

- **Route Optimization**
  - Custom Dijkstra's algorithm implementation
  - Shortest path calculation between all locations
  - Depot-specific bin assignments (10 bins per depot)
  - Real-time route generation

- **Collection Scheduling**
  - Preview collectible bins before selecting depot
  - Automated truck allocation
  - Driver assignment to trucks

### Phase 2: Live Tracking & Dynamic Updates
- **Live Truck Tracking**
  - Real-time location monitoring
  - Collection progress display (X/Y bins collected)
  - Truck status (Active/Inactive)

- **Dynamic Route Replanning**
  - Add new bins to active routes
  - Recalculate optimal path from current location
  - Asynchronous driver notifications

- **Simulated Collection**
  - Truck movement simulation with delays
  - Automatic bin collection updates
  - Remaining vs collected bin tracking

- **Bin Alerts**
  - Controller notifications for newly full bins
  - Threshold-based alerting system
  - Integration with active truck routes

## System Architecture

### Data Structures (Custom Implementations)

#### 1. MinHeap (Binary Min-Heap)
```cpp
- insert(vertex, distance): O(log n)
- extractMin(): O(log n)
- siftUp() / siftDown(): O(log n)
- Used for Dijkstra's priority queue
```

#### 2. Graph (Adjacency Matrix)
```cpp
- 60 vertices (50 bins + 5 dumps + 5 depots)
- Fully connected graph
- O(1) edge weight lookup
- Real travel times from Google Maps
```

#### 3. Dijkstra's Algorithm
```cpp
- Time Complexity: O((V + E) log V)
- Finds shortest path from depot to all bins
- Returns distance and path arrays
```

### System Components

```
┌─────────────────┐         ┌──────────────────┐
│   Controller    │────────▶│  Routing Engine  │
│   Dashboard     │         │  (Dijkstra)      │
└─────────────────┘         └──────────────────┘
        │                            │
        │                            ▼
        │                   ┌──────────────────┐
        └──────────────────▶│  Truck Manager   │
                            │  (5 Trucks)      │
                            └──────────────────┘
                                     │
                                     ▼
                            ┌──────────────────┐
                            │  Driver Interface│
                            │  (View & Track)  │
                            └──────────────────┘
```

## Installation

### Prerequisites
- C++ Compiler (g++ with C++11 support)
- Windows OS (uses `conio.h` for password masking)

### Compilation
```bash
g++ -o WasteManagement WasteManagement_Phase2.cpp -std=c++11
```

### Running the Program
```bash
./WasteManagement.exe
```

## Usage

### Controller Workflow

1. **Login**
   - Username: `controller1`
   - Password: `pass123` (displayed as `*****`)

2. **View Bin Data**
   - Select day (1-3) and hour (0-23)
   - View fill levels for all 50 bins
   - Time slot is marked as USED

3. **Schedule Collection**
   ```
   Step 1: Select Time → Day & Hour
   Step 2: Set Threshold → e.g., 75%
   Step 3: Preview → See collectible bins for all depots
   Step 4: Select Depot → Choose depot/truck (56-60)
   ```

4. **Live Tracking**
   - Monitor all active trucks
   - View current location and progress
   - See new bin alerts

5. **Dynamic Replanning**
   - Select truck to update
   - Add new bin to route
   - System recalculates optimal path

### Driver Workflow

1. **Login**
   - Username: `driver1` to `driver5`
   - Password: `pass123`

2. **View Route**
   - See assigned truck and route
   - View bins to collect

3. **Live Tracking**
   - Monitor own progress
   - Receive route change alerts
   - See collected vs remaining bins

## Data Files

### locations.csv
```csv
LocationID,Type,Name,Sector,Street,Latitude,Longitude
1,BIN,Bin F-10/1-1,F-10/1,Street 1,33.6938,73.0538
...
```
- 60 locations total
- Real Islamabad coordinates

### travel_times.csv
```csv
from_id,to_id,travel_time_minutes
1,2,5
1,3,8
...
```
- 3600+ travel time entries
- Complete graph connectivity

### bin_fill_levels.csv
```csv
BinID,Day,Hour,FillLevel
1,1,0,45
1,1,1,48
...
```
- 3600 records (50 bins × 3 days × 24 hours)
- Fill levels 0-100%

### accounts.txt
```
username,password,type,fullname
controller1,pass123,CONTROLLER,Admin Controller
driver1,pass123,DRIVER,Ahmed Khan
...
```

## Technical Details

### Algorithms Implemented

**Dijkstra's Shortest Path:**
- Custom MinHeap for priority queue
- No external libraries used
- Handles 60-vertex fully connected graph
- Returns optimal paths for waste collection

**Nearest Neighbor Heuristic:**
- Combined with Dijkstra for multi-bin collection
- Greedy approach to visit nearest collectible bin
- Ensures all bins collected before returning to dump

### Key Classes & Structures

```cpp
- MinHeap: Priority queue for Dijkstra
- Graph: Adjacency matrix representation
- Location: Bin/depot/dump location data
- BinFillRecord: Hourly fill level data
- TruckStatus: Real-time truck state
- Route: Optimized collection path
- UserAccount: Authentication data
```

### Performance

- **Route Calculation:** < 1 second for 10 bins
- **Live Tracking:** Real-time updates with 2-second simulation delay
- **Memory:** Efficient adjacency matrix (O(V²))

## Project Structure

```
1_finalproject/
├── WasteManagement_Phase2.cpp    # Main source code (1260+ lines)
├── WasteManagement.exe            # Compiled executable
├── locations.csv                  # 60 location records
├── travel_times.csv               # 3600+ travel time entries
├── bin_fill_levels.csv            # 3600 bin fill records
├── accounts.txt                   # User accounts
└── README.md                      # This file
```

## Demo Credentials

### Controller Access
- **Username:** `controller1`
- **Password:** `pass123`

### Driver Access
- **Username:** `driver1`, `driver2`, `driver3`, `driver4`, `driver5`
- **Password:** `pass123` (all drivers)

### Depot-Driver Mapping
- Depot 56 (F-10) → driver1 → Bins 1-10
- Depot 57 (E-11) → driver2 → Bins 11-20
- Depot 58 (G-10) → driver3 → Bins 21-30
- Depot 59 (H-8) → driver4 → Bins 31-40
- Depot 60 (I-9) → driver5 → Bins 41-50

## Screenshots

### Main Menu
```
===== WASTE COLLECTION ROUTING OPTIMIZATION =====
Smart City Islamabad - Phase 2
=================================================
1. Controller Login
2. Driver Login
3. Register
4. Exit
=================================================
```

### Schedule Collection (With Preview)
```
--- Step 3: Preview Collectible Bins ---
Available Depots and their collectible bins at Day 1, Hour 8:00 (>= 75%):
----------------------------------------------------------------------
Depot 56 - F-10 (Bins 1-10):   3 bins -> 2 5 9 
Depot 57 - E-11 (Bins 11-20):  5 bins -> 11 13 15 18 20
Depot 58 - G-10 (Bins 21-30):  No collectible bins
Depot 59 - H-8 (Bins 31-40):   2 bins -> 35 38 
Depot 60 - I-9 (Bins 41-50):   4 bins -> 42 45 47 50 
----------------------------------------------------------------------
```

### Live Tracking
```
=== LIVE TRUCK TRACKING - PHASE 2 ===
Current Time: Day 1, Hour 8:00

[Truck 56 - Driver: driver1]
Status: Active
Current: Bin F-10/1-3
Progress: 2/3 bins collected
Collected: 2 5 
Remaining: 9
```

## Academic Context

**Course:** Data Structures  
**Semester:** Fall 2023  
**Institution:** [Your University]  
**Project Type:** Final Project (Phase 1 + Phase 2)

### Requirements Met
- Custom heap implementation (no STL priority_queue)  
- Custom graph implementation (adjacency matrix)  
- Dijkstra's algorithm from scratch  
- Real Google Maps data integration  
- 50+ bins, 5 dumps, 5 depots  
- 3-day hourly simulation  
- Phase 1: Basic routing  
- Phase 2: Live tracking & dynamic updates  

## Contributing

This is an academic project. If you're a student working on a similar assignment, please use this as reference only and implement your own solution.

## License

This project is submitted as academic coursework. All rights reserved.



## Acknowledgments

- Google Maps for real Islamabad location data
- Course instructor for project specifications
- Data Structures course materials


---

**Star this repository if you found it helpful!**

**Keywords:** waste management, routing optimization, dijkstra algorithm, smart city, IoT, C++, data structures, graph algorithms, Islamabad
