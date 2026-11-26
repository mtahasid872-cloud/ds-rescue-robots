# AI Rescue Robots – Data Structures Lab Project (Fall 2026)

| Name | Roll Number | Section |
|---|---|---|
| Wajeeha Maryam | 25I-0103 | AI-B |
| Fizza Abid | 25I-0020 | AI-B |
| Taha Siddiqui | 25I-2539 | AI-C |

A C++ simulator that loads a disaster scenario, runs rescue robots step by step, and generates a simulation record and final statistics.

The project uses only `iostream`, `fstream`, and `string`. All data structures are implemented manually without STL containers.

## Build and Run

```sh
g++ -std=c++17 src/*.cpp -o sim
./sim
```

Or use:

```sh
make
```

The program asks for a scenario file and an output record file. Press Enter to use the default files.

```sh
Scenario file: data/scenario_provided.txt
Record file: simulation_record.txt
```

Additional commands:

- `make all-runs` – runs all six scenario files.
- `make test` – runs regression tests.

## Project Files

| File | Description |
|---|---|
| `main.cpp` | Starts the program and runs the simulation |
| `helpers.*` | String and validation functions |
| `environment.*` | Locations, roads, graph, and Dijkstra algorithm |
| `robot.*` | Robot records and management |
| `rescue_request.*` | Rescue requests and priority heap |
| `event_manager.*` | Event storage and sorting |
| `simulation_events.cpp` | Handles simulation events |
| `scenario_loader.*` | Loads and validates scenario files |
| `simulation.*` | Main simulation logic |
| `statistics.*` | Simulation records and counters |
| `simulation_report.cpp` | Prints loaded data and final statistics |

## Data Structures

| Data Structure | Purpose |
|---|---|
| Graph with adjacency lists | Stores locations and roads |
| Dynamic arrays | Stores robots, requests, locations, and roads |
| Binary max-heap | Processes highest-priority requests first |
| Dijkstra arrays | Finds shortest routes |
| Sorted event array | Processes scheduled events |
| Resizable array | Stores simulation record lines |

## Simulation Rules

- Events are processed before new requests.
- Requests are prioritized by urgency, report time, and request ID.
- Robots are selected based on capability, route cost, and robot ID.
- Dijkstra's algorithm finds routes through open roads.
- Robots reroute or abort when roads become blocked.
- Failed requests are marked when no capable robot can perform the work.
- Robots recharge when their battery falls below 50%.
- Invalid state changes are recorded as `REJECTED`.

## Data Files

| File | Description |
|---|---|
| `scenario_provided.txt` | Main provided scenario |
| `scenario_small_city.txt` | Small city scenario |
| `parser_edge_cases.txt` | Parser edge cases |
| `stress_scenario.txt` | Large scenario for stress testing |
| `invalid_count_mismatch.txt` | Tests incorrect record counts |
| `invalid_unknown_reference.txt` | Tests invalid location references |

The `tests/` directory contains additional regression test files and their expected results.

## Simulation Record

Each record line follows this format:

```text
[t=12] TAG: details
```

Records include events such as `ASSIGN`, `ROUTE`, `ARRIVE`, `COMPLETE`, `REROUTE`, `ABORT`, `CHARGE_START`, and `REJECTED`.