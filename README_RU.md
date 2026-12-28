# Orbit Maze

[English](README.md) | Русский

Waveshare RP2350-Touch-LCD-2.1 · 480×480 · QMI8658 · Pico SDK

Наклоняй плату, чтобы провести шарик в центр случайного лабиринта. Тап открывает паузу. Касание стены отнимает 1 / 5 / 10 секунд на Easy / Normal / Hard. Последние десять секунд звучит обратный отсчёт.

## [OrbitMaze-05.uf2](firmware/OrbitMaze-05.uf2) · [SHA-256](firmware/SHA256SUMS)

Подключи USB-C с передачей данных. Зажми BOOT, нажми и отпусти RST, отпусти BOOT. Скопируй UF2 на диск RP2350. Прошивка заменит текущую программу. При запуске положи плату ровно. При зависании калибровки отключи и верни питание.

Проверено на плате. Один раз при запуске потребовалось отключить и вернуть питание.

## Сборка

Pico SDK 2.2.0 · Arm GNU Toolchain 13.3.Rel1 · CMake · Ninja · Python 3

~~~sh
export PICO_SDK_PATH=/path/to/pico-sdk
cmake -S . -B build -G Ninja -DPICO_NO_PICOTOOL=1
cmake --build build
python3 pack.py
~~~

[MIT](LICENSE) · [Third-party notices](THIRD_PARTY.md)
