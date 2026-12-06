# 🌌 Black Hole Simulator

A real-time, GPU-accelerated black hole visualization built with **C, OpenGL, and GLSL compute shaders**.

The project simulates the visual appearance of a black hole, featuring gravitational lensing, an animated accretion disk, glowing photon-ring effects, and a procedural deep-space environment.

## ✨ Features

- **GPU-accelerated rendering** using OpenGL compute shaders.
- **Gravitational lensing** approximation to bend light around the black hole.
- **Animated accretion disk** with turbulence, rotation, and glowing hot spots.
- **Relativistic visual effects**, including approximate Doppler beaming and gravitational redshift.
- **Photon-ring glow** around the black hole.
- **Procedural space environment** with stars and nebula-like details.
- **Interactive camera** with mouse rotation and zoom.
- **Adjustable rendering quality** for different hardware capabilities.
- **Automatic camera orbit** for continuous visualization.

## 🖥️ Technologies

| Technology | Purpose |
|---|---|
| C | Core application |
| OpenGL 4.3+ | Graphics rendering |
| GLSL 4.30 | Compute and graphics shaders |
| GLFW | Window and input management |
| libepoxy | OpenGL function loading |
| CMake | Build system |

## 🎮 Controls

| Key / Input | Action |
|---|---|
| Mouse drag | Rotate camera |
| Mouse scroll | Zoom in / out |
| `A` | Toggle automatic orbit |
| `G` | Toggle grid |
| `Space` | Pause / resume animation |
| `R` | Reset camera |
| `1` | Low quality |
| `2` | Medium quality |
| `3` | High quality |
| `Esc` | Exit |

## 📦 Requirements

- Linux
- C compiler (GCC or Clang)
- CMake
- OpenGL 4.3 or newer
- GLFW 3
- libepoxy
- Compatible GPU

### Install dependencies on Ubuntu

```bash
sudo apt update

sudo apt install build-essential cmake pkg-config \
    libglfw3-dev libepoxy-dev libgl1-mesa-dev
```

## 🚀 Build and Run

Clone the repository:

```bash
git clone https://github.com/YOUR_USERNAME/black-hole-simulator.git

cd black-hole-simulator
```

Configure the project:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
```

Build:

```bash
cmake --build build -j4
```

Run:

```bash
./build/blackhole
```

## 📁 Project Structure

```text
black-hole-simulator/
│
├── CMakeLists.txt
│
├── src/
│   └── main.c
│
├── shaders/
│   ├── geodesic.comp
│   ├── screen.vert
│   └── screen.frag
│
└── README.md
```

## ⚙️ Performance

The simulator uses GPU compute shaders to perform its rendering calculations.

Rendering quality can be adjusted using `1`, `2`, and `3` to accommodate different GPU capabilities.

Performance depends on GPU architecture, driver support, display resolution, and selected quality.

## 🔬 Scientific Note

This project is a **visual simulation**, not a complete general-relativity solver.

Gravitational lensing, Doppler effects, gravitational redshift, and photon-ring appearance are approximated for visualization. The accretion disk is procedurally animated rather than calculated using a complete physical model.

The project is intended for computer graphics experimentation and educational visualization.

## 🛠️ Future Improvements

- More accurate Schwarzschild geodesic integration.
- Improved photon-ring rendering.
- More physically based accretion disk modelling.
- Additional camera and visualization modes.
- Adaptive rendering quality.
- Further GPU performance optimizations.

## 📜 License

Choose a license for the project before distributing it. For example, you can use the MIT License by adding a `LICENSE` file.

---

**Built with C, OpenGL, and curiosity about the universe. 🌌**