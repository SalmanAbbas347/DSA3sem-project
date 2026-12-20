# Islamabad Smart Waste Collection & Route Optimization

C++17 + Qt 6 (Widgets + Network). Interactive **real map** with a modern basemap colour-graded to match the dark UI (dark navy map by default; no API key; needs internet; tiles cached on disk afterwards) with **all 72 Islamabad sectors** named on it.

## Sectors on the map
Every planned + constructed sector in Zone I & II is a node on the map and in the searchable **All sectors** list:

| Series | Sectors |
|---|---|
| B | B-17 – B-18 |
| C | C-13 – C-17 |
| D | D-11 – D-17 |
| E | E-7 – E-17 |
| F | F-5 – F-17 |
| G | G-5 – G-17 |
| H | H-8 – H-17 |
| I | I-8 – I-18 |

Some western sectors (e.g. C-13, F-13, I-17) are planned / still developing; they are included so any sector can be picked. Islamabad's grid is rotated (higher number = south-west, next letter = south-east), so sector centres are generated from the real centre of F-6 using those two step vectors — each pin lands inside its actual sector on the map tiles. Roads connect each sector to its grid neighbours.

## Run in VS Code
1. Install Qt 6 (MinGW or MSVC kit) and the VS Code extensions: **CMake Tools**, **C/C++**.
2. Open this folder in VS Code (File > Open Folder).
3. Pick the kit that matches your Qt (e.g. "GCC ... mingw" for `mingw_64`), then press **F7** (Build) and **Ctrl+F5** (Run).
   - Qt in a non-standard folder? Add to `.vscode/settings.json`:
     `"cmake.configureSettings": { "CMAKE_PREFIX_PATH": "D:/Qt/6.7.2/mingw_64" }`

## Using the app
- **Choose a sector to collect from**: click its name in the **All sectors** list (search box filters it, e.g. `G-11`), or click its labelled pin on the map. The map flies to the sector and asks for urgency 1–5 (5 = Critical, collected first). Chosen sectors get a coloured dot in both the list and on the map.
- Drag = pan, wheel / double-click = zoom. The ◎ button (bottom-left) fits all sectors back into view; the **Map** button cycles the basemap style: **Dark** (default, navy-tinted dark canvas matching the UI) → **Light** (clean minimal gray) → **Satellite** (Esri World Imagery with labels) → **Streets** (OpenStreetMap, desaturated to a modern gray). Tiles are colour-graded in code (`gradeTile` in `gui/Gui.h`) so no style looks beige or dated. If a tile provider is unreachable, tiles fall back to OpenStreetMap automatically.
- **Plan optimal route**: the truck always heads for a most urgent remaining sector (priority queue) — if several sectors share the highest urgency, the **nearest** of them (by Dijkstra distance from the truck) goes first, so equal-priority sectors are never visited in a wasteful order — and Dijkstra finds the shortest path to it through the neighbouring sectors. **En-route pickup:** any pending sector lying on that path is collected on the way past, even if its priority is low — the truck never drives past garbage and comes back for it. The numbered badges on the map show the actual collection order, and each time the truck reaches a sector a green pulse and a "✓ Waste collected" popup animate at that sector, whose pin then turns into a green check. Once all garbage is collected, the truck returns to the truck stand (I-9) and stops there (✓ All collected) — it does not loop the route. Pressing **Plan optimal route** again restarts the drive.
- **Random demo** adds 7 random requests from the developed core (E–I, up to number 13).

## Code map
- `src/backend/Backend.h` (**backend logic**): HashTable (chaining), Heap (priority queue), graph of all 72 sectors, Dijkstra, route planner.
- `src/gui/Gui.h` (**GUI — map**): tile map (Dark / Light / Satellite / Streets styles, colour-graded), pan/zoom, sector labels, graph + route drawing, animated truck.
- `src/main.cpp` (**GUI — window/panels**): floating cards (all-sectors list, priority queue) and styling.
