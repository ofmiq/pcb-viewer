# PCB Viewer

A C-based application for aligning, processing, and visualizing PCB (Printed Circuit Board) images.

The project focuses on image registration and large-image visualization, providing tools for matching overlapping PCB photographs and combining them into a common coordinate system.

## Features

- **Feature detection**: ORB-based keypoint detection and BRIEF descriptors
- **Multi-scale matching**: image pyramids and hierarchical feature matching
- **Image registration**: robust homography estimation using RANSAC
- **Geometric transformations**: alignment of images in a shared coordinate system
- **Layer management**: organize and manage multiple registered images
- **Large-image rendering**: tiled rendering and caching for efficient visualization
- **Image blending**: smooth transitions between overlapping image regions
- **Graphical interface**: interactive desktop application built with GTK4

## Technologies

- **Language:** C99
- **Build system:** CMake
- **GUI:** GTK4
- **Rendering:** Cairo
- **Numerical computations:** GNU Scientific Library (GSL)
- **Concurrency:** POSIX Threads
- **Image processing:** ORB, BRIEF, image pyramids, RANSAC

## Dependencies

- GCC (C99)
- CMake
- GNU Make
- pkg-config
- GTK4
- Cairo
- GNU Scientific Library (GSL)
- POSIX Threads

## Build & Run

**Release (default)**

Builds only the application. Tests and demo are excluded.

```bash
cmake -S . -B build_release -DCMAKE_BUILD_TYPE=Release
cmake --build build_release -j$(nproc)
./build_release/gui/pcb_viewer
```

**Debug**

Builds the application, all test executables, and `render_demo`.

```bash
cmake -S . -B build_debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build_debug -j$(nproc)
./build_debug/gui/pcb_viewer
```

**Run tests (Debug only)**

```bash
ctest --test-dir build_debug --output-on-failure
```

**Optional sanitizers (AddressSanitizer + UBSan, Debug only)**

```bash
cmake -S . -B build_asan \
    -DCMAKE_BUILD_TYPE=Debug \
    -DPCB_ENABLE_SANITIZERS=ON

cmake --build build_asan -j$(nproc)
ctest --test-dir build_asan --output-on-failure
```
