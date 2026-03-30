# walvis 

## Overview

3D visualizer wallpaper built on opengl.

## Steps

- Create visualizer in simple glfw window
- visualizer option 1 will be a sphere where there are points around the sphere and as each thread or process increases in activity it pulls points of the sphere outwards.

Build & run (bash scripts)
-------------------------

Use the provided scripts to install dependencies and build the project.

Install system deps (may prompt for sudo):

```bash
./scripts/install_deps.sh
```

Build:

```bash
./scripts/build.sh
```

Run:

```bash
./build/walvis [mode]
```

Modes:
- `sphere` (default): elastic wireframe sphere deformation based on per-core CPU usage
- `brain`: loads `models/brain.obj` and applies a smooth blended gradient color field from per-core CPU usage

Examples:

```bash
./build/walvis
./build/walvis brain
./build/walvis --mode=brain
./build/walvis --list-modes
```

Architecture notes:

- Visualizers are modular classes in `src/visualizers/` implementing `IVisualizer`.
- Add a new mode by creating a new visualizer class and registering it in `src/main.cpp`.