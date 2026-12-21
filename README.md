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
