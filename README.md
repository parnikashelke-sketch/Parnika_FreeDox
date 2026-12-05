# Parnika_FreeDox

**Freedox (Free the Spider)** is an interactive graphical visualizer for **Depth-First Search (DFS) with Stack-based Backtracking** on a 6x6 maze.

## Files

- `index.html` — Standalone HTML5 Canvas graphical version (runs directly in any modern browser with zero dependencies; compatible with GitHub Pages).
- `main.c`, `stack.c`, `stack.h` — Desktop C implementation using [Raylib](https://www.raylib.com/).

## Running the Browser Graphical Version

Open `index.html` directly in your web browser (or enable **GitHub Pages** on the `main` branch to play online).

### Controls
- **AUTO: ON / MANUAL STEP** (`P`): Switch between automatic animation and step-by-step mode.
- **PUSH / POP** or **Space**: Advance one DFS step (in Manual mode, or `Space` anytime before solving).
- **RESET** (`R`): Restart the maze from `A (0,0)`.
- **Speed slider** (Web version): Adjust step delay between `0.10s` and `0.90s`.

## Building the C / Raylib Version

Requires Raylib (4.x / 5.0 API) and a C compiler such as MinGW `gcc`:

```bash
gcc main.c stack.c -o freedox -lraylib -lopengl32 -lgdi32 -lwinmm
```
