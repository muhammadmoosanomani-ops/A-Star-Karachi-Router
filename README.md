# Karachi A\* Routing Engine

A lightweight C++17 & Raylib spatial pathfinding simulator for Karachi's major road network. Computes real-time routes using **A\*** over Haversine distances and live speed limits with interactive road closures and traffic tuning.

## Project Structure

- `main.cpp` — Entry point, main loop, road state syncing, and render pipeline
- `Graph.h` — Adjacency-list graph, Haversine heuristic, and A\* search
- `MapLoader.h` — CSV parser for hubs and road segments
- `MapViewport.h` — Lat/Lon-to-screen projection, bounding box, and ETA/distance metrics
- `MapController.h` — 2D camera state, cursor-anchored zoom, bounds clamping, and input handling
- `MapPicker.h` — Stateless world-space geometry and node/edge hit-testing
- `MapRenderer.h` — World rendering (grid, speed-tiered roads, active path, node pins, D-pad)
- `HudRenderer.h` & `HudWidgets.h` — 380px sidebar layout, live road inspector, turn-by-turn list, and legend
- `nodes.csv` & `edges.csv` — 18 Karachi hubs and 30 directed/bidirectional road segments

## Project Perks

- **Dual-Mode A\* (`[M]`):** Toggle between **Fastest** (travel time) and **Shortest** (distance) routing in real time.
- **Live Road Inspector:** Click any road to close/reopen it (**Right-Click** or button) or adjust speed limits (`±10 km/h` via UI or **Up/Down** keys) with instant route recalculation and two-way edge syncing.
- **Smooth 2D Camera:** Cursor-anchored zoom (`0.85x–6.0x`), mouse drag, `WASD`, on-screen D-pad, `[R]` reset, and automatic viewport clamping.
- **Clean Modular Design:** Strict separation between pathfinding, camera/input, hit-testing, world rendering, and HUD widgets.
- **Fast & Lightweight:** Built with C++17 STL and Raylib—compiles into a single standalone binary.

## Project Limitations

- **Macro-Level Graph:** Covers 18 major Karachi hubs and 30 roads rather than full street-level OpenStreetMap data.
- **Straight-Line Segments:** Renders direct edges between hubs without curved road polylines.
- **Label Density at `1.0x`:** Central hubs (_NIPA_, _Hasan Square_, _Millennium Mall_) overlap slightly until zoomed in.
- **In-Memory Edits Only:** Road closures and speed changes reset when the app closes (not saved back to `edges.csv`).
- **Windows Font Path:** Loads `Segoe UI` from `C:/Windows/Fonts/`, falling back to Raylib's default font on non-Windows OSes.

## Build & Run

```bash
(compile)
C:/raylib/w64devkit/bin/g++.exe -std=c++17 -O2 -I. main.cpp -o main.exe -IC:/raylib/raylib/src -LC:/raylib/raylib/src -lraylib -lopengl32 -lgdi32 -lwinmm
(run)
./main.exe

```
