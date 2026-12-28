![Vault Heist project banner](docs/project-banner.svg)

# Vault Heist: The Living Vault

A GUI puzzle-strategy game that teaches binary trees, BSTs, AVL trees, Max Heaps and Heap Sort.
You are a thief; the vault is a tree; every room you enter raises the alarm. All data structures
are implemented **from scratch** (no STL containers, no library trees / priority queues).

## Project screens

The first four rooms in Guard Patrol turn green as I follow the preorder traversal. Which room comes next?

**Guard Patrol**

[![Four correct moves in preorder. The next room is 69.](docs/screens/play.webp)](docs/screens/play.webp)

<details>
<summary>View main menu · campaign map · sandbox</summary>

**Main menu**

[![The opening menu offers a campaign, daily puzzles and a free-play sandbox.](docs/screens/menu.webp)](docs/screens/menu.webp)

**Campaign map**

[![The first of 20 levels is open. Each act introduces a different tree structure.](docs/screens/map.webp)](docs/screens/map.webp)

**Sandbox**

[![A randomly generated binary search tree with 12 nodes.](docs/screens/sandbox.webp)](docs/screens/sandbox.webp)

</details>

*The game ran with a headless graphics adapter using the original C++ drawing code, font and artwork. Native SFML rendering may vary slightly.*

[Project page](https://muhammad-zaid-folio.workspace-620377.chatgpt.site/projects/vault-heist) · [More projects](https://muhammad-zaid-folio.workspace-620377.chatgpt.site/projects)

## 1. Requirements
* C++17 compiler (MSVC 2019+/Visual Studio, GCC 9+, Clang 10+)
* **SFML 3.0.x** (Graphics, Window, System) - only needed for the game; the model, unit tests and benchmarks need no SFML
* `arial.ttf` in the working directory (copy it from `C:\Windows\Fonts\arial.ttf`). Optional: `image.png` (menu background) and `map_background.png`.

## 2. Folder layout
```
main.cpp                      application + state machine (menu / map / game / sandbox / endless / ...)
-- model (no GUI dependency) ---------------------------------------------------------
BinaryTree.hpp  BST.hpp  AVLTree.hpp  MaxHeap.hpp  Validator.hpp  EventLog.hpp  Queue.hpp  Util.hpp
SaveManager.hpp  ScoreSystem.hpp  LevelManager.hpp
-- GUI -------------------------------------------------------------------------------
LayoutEngine.hpp  AnimationController.hpp  Renderer.hpp  GameScreen.hpp  SandboxScreen.hpp
EndlessScreen.hpp  InfoScreens.hpp  Menu.hpp  LevelMap.hpp
data/levels.json              the 20 levels (data driven)      docs/LEVEL_GUIDE.md  how to add levels
tests/test_main.cpp           118 unit tests (model only)      tests/test_report.txt
tests/gui_logic_test.cpp      bot that plays all 20 levels     tests/gui_logic_report.txt
benchmark/benchmark.cpp       section-10 benchmarks            benchmark/benchmark_results.md
tools/make_screenshots.cpp    regenerates docs/screenshots
docs/Project_Report.docx      written report (architecture, complexity, benchmarks, screenshots)
```

## 3. Build and run
**Visual Studio:** create a C++ console project, add every `.hpp` and `main.cpp`, link SFML 3 (Graphics, Window, System), C++17. Set the *working directory* to the folder containing `data/` and `arial.ttf`.

**CMake (Linux / macOS / Windows):**
```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
cd build && ./vault_heist          # game (needs data/ + arial.ttf beside it; CMake copies data/)
ctest --output-on-failure          # unit tests (also ./unit_tests)
./benchmark > benchmark_results.md
```
**Model tests without SFML** (any g++):
```
g++ -std=c++17 -O2 tests/test_main.cpp -o unit_tests && ./unit_tests tests/test_report.txt
g++ -std=c++17 -O2 benchmark/benchmark.cpp -o benchmark && ./benchmark
```

## 4. Game controls
| Key / mouse | Action |
|---|---|
| Arrows / W A S D | menu navigation; in BST/AVL walking levels LEFT / RIGHT = go to that child |
| Enter | confirm menu / submit typed number / "steal" (3.5) / next level on result card |
| Mouse click | click rooms (answers, selection) and array cells (Act 4) |
| Mouse wheel / drag background | zoom / pan the tree; **Tab** = fit to window |
| Z | undo (snapshot based; alarm is *not* refunded) |
| H | hint (caps stars at 2) |
| P | replay the event log from the start; **Space** pause/resume; **, / .** step back / forward one event; **- / =** slower / faster |
| F5 | reset level (same seed) |
| Esc | back (game -> map -> menu) |
| 1-4, 0-9 | rotation case / prediction / typed numbers (see level briefing) |
| L / R | rotate left / right at the selected room (Act 3, Endless) |
| E / B / F | Act 4: Extract max / Build heap (auto) / heapify root (auto) |

Left/Right arrows are used for *navigation* in BST levels, so single-stepping the animation uses `,` and `.` instead of Left/Right.

**Sandbox keys:** type digits, then `I` insert, `D` delete, `S` search, `K` k-th smallest, `N` rank, `Q` range (`lo hi` separated by Space/Comma),
`U`/`P` successor/predecessor, `[` `]` rotate at key, `M` mirror (binary tree), `G` random, `C` clear, `V` validate, `H` stats, `F1-F4` traversals,
`Tab` switch Binary/BST/AVL/Heap, heap: `E` extract, `B` build, `O` heap sort, `Z` undo.

## 5. Modes
* **Campaign** - 4 acts x 5 levels (20 levels), stars, locked levels (a level unlocks when the previous one has >= 1 star).
* **Endless Survival** - operations stream into an unbalanced tree; unbalanced rooms raise the alarm; click a room + `L`/`R` to rotate. Score = seconds survived (local leaderboard). The current vault is saved when you leave and validated on resume.
* **Sandbox** - free editor for all four structures with every operation animated.
* **Leaderboard / Settings** - top-10 survival times; animation speed; reset progress.

## 6. Scoring (spec 2.2 / 2.4)
Alarm capacity = `ceil(1.5 x optimal) + 2`. Optimal steps are computed by the model, never hand-typed.
Stars: 3 = steps <= optimal and no penalties; 2 = steps <= 1.25 x optimal and <= 1 penalty; 1 = finished within capacity; 0 = alarm full.
Score = `1000 - 10 x alarm - penalty points + bonuses` (floored at 0). A hint caps the rating at 2 stars.

## 7. Save files
`save.dat` (stars, best scores, animation speed, endless seed/tree, heap array + active size - text), `leaderboard.txt`. Trees are stored as preorder with `#` null markers, e.g. `50 30 # # 70 60 # # #`; AVL height/size are recomputed on load and the Validator runs before a loaded vault is used.
