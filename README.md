# Orbit Maze

English | [Русский](README_RU.md)

Waveshare RP2350-Touch-LCD-2.1 · 480×480 · QMI8658 · Pico SDK

Tilt to steer the ball to the centre of a procedural maze. Tap to pause. Wall contacts cost 1 / 5 / 10 seconds on Easy / Normal / Hard. The last ten seconds use a countdown beep.

## [OrbitMaze-05.uf2](firmware/OrbitMaze-05.uf2) · [SHA-256](firmware/SHA256SUMS)

Connect the data USB-C port. Hold BOOT, tap RST, release BOOT. Copy the UF2 to the RP2350 volume. This replaces the installed program. Keep the board flat during startup. If calibration stalls, power cycle.

Tested on the board; one startup stall cleared after a power cycle.

## Build

Pico SDK 2.2.0 · Arm GNU Toolchain 13.3.Rel1 · CMake · Ninja · Python 3

~~~sh
export PICO_SDK_PATH=/path/to/pico-sdk
cmake -S . -B build -G Ninja -DPICO_NO_PICOTOOL=1
cmake --build build
python3 pack.py
~~~

[MIT](LICENSE) · [Third-party notices](THIRD_PARTY.md)
