# nbody

https://github.com/user-attachments/assets/eb31f5cf-1a9a-4e84-a708-f3516d10c34d

A real-time N-body gravity simulator with a Vulkan renderer. Simulations are defined in YAML files, and can run on either the GPU (default) or the CPU, with an optional Barnes-Hut approximation for large particle counts.

This is a rewrite of an older project of mine, hopefully a whole lot better this time around.

Heavily inspired by [this video](https://www.youtube.com/watch?v=nZHjD3cI-EU]), its a great watch and provided code inspiration

## Quick start

```bash
git clone https://github.com/Joey574/nbody
cd nbody
cmake -B build
cmake --build build -j
./bin/nbody --cpu --bh -f simulations/big2spiral.yml
```

Press `space` to unpause. The build step assumes the dependencies for your platform are installed, see [Build](#build).

## Build

### Requirements

- CMake, Git, and a C++23 compiler
- OpenMP
- A Vulkan-capable GPU driver (the Vulkan loader is found at runtime)
- Network access on first configure, since CMake fetches its dependencies

### Linux

**1. Install the base dependencies:**

```bash
# Debian / Ubuntu
sudo apt update
sudo apt install build-essential cmake git pkg-config libvulkan1 mesa-vulkan-drivers

# Fedora
sudo dnf install gcc-c++ cmake git pkgconf-pkg-config vulkan-loader mesa-vulkan-drivers

# Arch
sudo pacman -S base-devel cmake git vulkan-icd-loader
```

`mesa-vulkan-drivers` covers AMD and Intel GPUs. For NVIDIA, install the proprietary driver (or `nvidia-utils` on Arch). On Arch, also install the Vulkan driver for your GPU, e.g. `vulkan-radeon` or `vulkan-intel`.

If you use Clang instead of GCC, also install the OpenMP runtime: `libomp-dev` (Debian/Ubuntu), `libomp-devel` (Fedora), or `openmp` (Arch).

**2. Install the windowing dependencies.** Not sure which you use? Run `echo $XDG_SESSION_TYPE`. Installing both sets gives you a single binary that works on either.

*X11:*

```bash
# Debian / Ubuntu
sudo apt install libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libxext-dev

# Fedora
sudo dnf install libX11-devel libXrandr-devel libXinerama-devel libXcursor-devel libXi-devel libXext-devel

# Arch
sudo pacman -S libx11 libxrandr libxinerama libxcursor libxi libxext
```

*Wayland:*

```bash
# Debian / Ubuntu
sudo apt install libwayland-dev libxkbcommon-dev wayland-protocols extra-cmake-modules

# Fedora
sudo dnf install wayland-devel libxkbcommon-devel wayland-protocols-devel extra-cmake-modules

# Arch
sudo pacman -S wayland libxkbcommon wayland-protocols extra-cmake-modules
```

**3. Clone and build:**

```bash
git clone https://github.com/Joey574/nbody
cd nbody
```

With both sets of windowing dependencies installed (the default):

```bash
cmake -B build
cmake --build build -j
```

With only one set installed, disable the other backend:

```bash
# X11 only
cmake -B build -DGLFW_BUILD_WAYLAND=OFF
cmake --build build -j

# Wayland only
cmake -B build -DGLFW_BUILD_X11=OFF
cmake --build build -j
```

### Windows

Builds use [MSYS2](https://www.msys2.org/) with the UCRT64 toolchain. Open an **MSYS2 UCRT64** shell and run:

```bash
pacman -S --needed \
    git \
    mingw-w64-ucrt-x86_64-gcc \
    mingw-w64-ucrt-x86_64-cmake \
    mingw-w64-ucrt-x86_64-libgomp
```

```bash
git clone https://github.com/Joey574/nbody
cd nbody
cmake -B build
cmake --build build -j
```

The Vulkan runtime ships with your GPU driver, so no extra install is needed. The binary is `bin/nbody.exe`.

### macOS

Install the Xcode Command Line Tools (`xcode-select --install`) and [Homebrew](https://brew.sh/), then:

```bash
brew install cmake libomp molten-vk
```

```bash
git clone https://github.com/Joey574/nbody
cd nbody
cmake -B build \
    -DCMAKE_PREFIX_PATH="$(brew --prefix);$(brew --prefix libomp)"
cmake --build build -j
```

If CMake picks up a Homebrew compiler instead of Apple Clang, force it with `CC=/usr/bin/clang CXX=/usr/bin/clang++` before the configure step.

## Usage

```bash
./bin/nbody [Options] -f path.yml
```

Press `space` to unpause the simulation.

| Option | Description |
| --- | --- |
| `-f`, `--file` | Simulation config file (YAML). **Required.** |
| `--cpu` | Run the computation on the CPU instead of the GPU |
| `--bh` | Use the Barnes-Hut algorithm |
| `-q`, `--quiet` | Quiet performance output |
| `--refresh` | Set the refresh rate of the performance output |
| `--pause` | Start the simulation paused |
| `--record` | Record frames to a video file (requires ffmpeg) |
| `--headless` | Disable rendering of window |
| `--fps` | Playback fps of the video |
| `--max-frames` | Automatically stop recording after this many frames |
| `--width` | Starting width of the window |
| `--height` | Starting height of the window |
| `--zoom` | Set the starting zoom level |
| `-x` | Set the camera's starting X position |
| `-y` | Set the camera's starting Y position |

Example configurations live in `simulations/`. A few to start with:

```bash
# Basic sample
./bin/nbody -f simulations/sample.yml

# My recommendation
./bin/nbody --cpu --bh -f simulations/big2spiral.yml
```

## Tests

```bash
ctest --test-dir build --output-on-failure
```

With multi-config generators (e.g. Visual Studio), add `-C Release`.

## Beyond the Requirements

* The scope of this project far exceeds the required effort
* The project relies on high performance software, requiring expanding someones knowledge
* The project makes heavy use of vulkan, which is an incredibly verbose GPU API
* The quadtree is not a data structure covered in class

Additional context
### Scope

This project required significant effort to complete, and was actually several years in the making, it crossed many domains, from graphics, to performance, to data structures & cross-platform support. This is the first time I ever made use of github workflows (```.github/workflows/ci.yml```) to ensure a system is buildable across platforms, and it was incredibly interesting to learn about

New features had to be created to allow for videos to be generated, which required ```src/graphics/FrameCapture``` and ```src/graphics/FrameData```

```src/graphics/DirectSum``` along with ```src/shaders/src/direct_sum.slang``` were written to support GPU direct sum. 

```src/quadtree``` was made from scratch to run Barnes Hut

```src/octree``` was made to allow for 3d Barnes Hut (on 3d branch)

```src/galaxy``` was revamped to allow for pretty galaxy initializations

### Performance Engineering

Properly utilizing and tuning OpenMP played a heavy role in the ability to parallelize this project, I learned a lot about how OpenMP does scheduling and the different kinds of arguments I can toy around with

```src/util/util.hpp``` provides most of the low level interface to AVX instructions, this is a build time ifdef, so we ensure the compiler always uses the best intrinsics available to it. It had to be significantly expanded upon during the creation of Barnes Hut to allow much cleaner software in other areas, masking, something I was unfamiliar with in regards to avx, made a major step up to allow for a simd quadtree & octree traversal

### Graphics Programming

Easily some of the most verbose part of this process, anything under ```src/renderer/``` or ```src/graphics``` required a monumental undertaking, although, most of the source was ripped from the official Vulkan tutorials & samples, much of it needed to be modified to accomodate the system, and none of it was copy & pasted, I believe even when directly copying code from another source, typing it out yourself can provide a significant amount of learning.
