# ARM Game Box – bare-metal games on the mbed LPC1768

Four games (**Tetris**, **Snake**, **Dino Run**, **Pong**) for the **mbed NXP LPC1768** and the **mbed Application Board**, written at register level in C++ and built with **Keil µVision**. No RTOS and no mbed library: every peripheral (GPIO, SSP/SPI, PWM, ADC, SysTick, IAP flash) is driven directly through the LPC17xx registers.

![Screens](docs/screens.png)

## Features

- Menu with 4 games, high scores, sound and light settings
- Sideways Tetris (10 × 20 board on a 128 × 32 LCD), Snake, an endless runner, and Pong for 1 player (vs CPU) or 2 players (potentiometers)
- Sound effects and jingles on the speaker (PWM)
- Colour feedback on the RGB LED
- High scores and settings saved in on-chip flash with wear levelling (128 records per sector)
- Pause (hold Center 1.5 s) and end screens shared by all games
- About 16 KB of flash and 4 KB of RAM

## Hardware

| Part | Details |
| --- | --- |
| MCU module | mbed NXP LPC1768: Cortex-M3, 100 MHz, 512 KB flash, 64 KB RAM |
| Carrier | mbed Application Board |
| Display | C12832 LCD, 128 × 32, ST7565R controller over SPI |
| Input | 5-way joystick, 2 potentiometers |
| Output | Speaker, RGB LED |

### Pin map

| mbed pin | LPC1768 | Function | Peripheral |
| --- | --- | --- | --- |
| p5 | P0.9 | LCD MOSI | SSP1 |
| p6 | P0.8 | LCD reset | GPIO |
| p7 | P0.7 | LCD SCK | SSP1 |
| p8 | P0.6 | LCD A0 | GPIO |
| p11 | P0.18 | LCD CS | GPIO |
| p12 / p13 / p14 / p15 / p16 | P0.17 / P0.15 / P0.16 / P0.23 / P0.24 | Joystick down / left / center / up / right | GPIO, pull-down |
| p19 / p20 | P1.30 / P1.31 | Potentiometers | ADC AD0.4 / AD0.5 |
| p23 / p24 / p25 | P2.3 / P2.2 / P2.1 | RGB LED red / green / blue (low = on) | GPIO |
| p26 | P2.0 | Speaker | PWM1.1 |

## Architecture

![Architecture](docs/architecture.png)

| File | Role |
| --- | --- |
| `src/board.cpp` | SysTick 1 ms tick, DWT microsecond delay, joystick, ADC |
| `src/lcd.cpp` | SSP1 at 12.5 MHz, ST7565R init, 512-byte frame buffer, 5×7 font, sprites |
| `src/sound.cpp` | PWM1 tones, non-blocking beeps, jingles |
| `src/led.cpp` | RGB LED colours and timed flashes |
| `src/storage.cpp` | High scores in flash sector 29 through the IAP ROM routines |
| `src/input.cpp` | Key edges, pause screen, end screen, scrolling menu |
| `src/main.cpp` | Splash, main menu, high-score and reset screens |
| `src/tetris.cpp`, `snake.cpp`, `dino.cpp`, `pong.cpp` | The games |

Every game uses the same non-blocking loop: poll the joystick, update the state when its own interval has passed, and redraw only when something changed.

![Game loop](docs/game-loop.png)

## Build with Keil µVision

Requirements: Keil MDK 5 (µVision), device pack **Keil::LPC1700_DFP**, and Python 3 on the PATH.

1. Open `keil/GameBox.uvprojx` in µVision.
2. Press **F7** (or *Project → Rebuild all target files*).

The project is already configured:

| Setting | Value |
| --- | --- |
| Device | NXP LPC1768 |
| Compiler | Arm Compiler 5.06 (the code is C++03, so Arm Compiler 6 works too) |
| IROM1 | 0x0, size 0x78000 (keeps flash sector 29 free for the scores) |
| IRAM1 | 0x10000000, size 0x7FE0 (top 32 bytes reserved for IAP) |
| Stack | 0x800 |

After each build, µVision runs:

```
fromelf --bin --output="$L@L.bin" "#L"
cmd /c python "$Plpc_checksum.py" "$L@L.bin" && copy /Y "$L@L.bin" E:\GameBox.bin
```

`lpc_checksum.py` writes the LPC17xx vector-table checksum (the boot ROM only starts code whose first 8 vector words add up to 0), then the binary is copied to the MBED drive. **If your MBED drive is not `E:`, change the drive letter** in *Options for Target → User → After Build, Run #2*.

## Flashing

Copy `keil/Objects/GameBox.bin` to the MBED drive (done automatically by the build step above) and press the reset button on the LPC1768 module.

## Controls

| Screen | Up | Down | Left | Right | Center |
| --- | --- | --- | --- | --- | --- |
| Menu | Previous | Next | Back | – | Select |
| Tetris | Move | Move | Rotate | Soft drop | Rotate |
| Snake | Up | Down | Left | Right | – |
| Dino Run | Jump | Duck / fall faster | – | – | Jump |
| Pong (1 player) | Paddle up | Paddle down | – | – | – |
| Pong (2 players) | Turn the two knobs | | | | |
| Any game | | | | | Hold 1.5 s: pause |

## Repository layout

```
src/              register-level drivers, services and games (Keil version)
keil/             µVision project, RTE startup files, lpc_checksum.py
legacy/mbed-ce/   first version, built with Mbed CE + GCC + CMake
docs/             figures used in this README
```

## License

MIT – see [LICENSE](LICENSE). The files in `keil/RTE/` are Arm/NXP device startup files distributed under their own licenses (see their headers).
