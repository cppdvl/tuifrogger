# tuifrogger

`tuifrogger` is a text-based Frogger-inspired game written in modern C++ (C++20) that runs entirely in the terminal and uses only keyboard controls.

## Gameplay

- Move the frog with `W`, `A`, `S`, `D` or the arrow keys.
- Press `q` to exit at any time.
- Navigate from the bottom “Start” line to the top “Goal” line while avoiding moving cars on the intermediate lanes.
- You have three lives per run and collisions will reset the frog back to the starting row.

## Building

Requires CMake 3.17+ and a C++20-capable compiler.

```sh
cmake -S . -B build
cmake --build build
```

## Running

```sh
./build/tuifrogger
```

The screen redraws every tick with the current lane layout, frog position, and remaining lives. Use the on-screen hints to time your movements between traffic waves.
