# Legacy version – Mbed CE

The first version of the game box, using the Mbed OS APIs (SPI, DigitalIn, PwmOut, Ticker). It has the four games and sound, but no RGB LED effects and no saved scores. It is about 56 KB, against about 16 KB for the register-level Keil version in `src/`.

## Build

Requirements: Arm GNU Toolchain, CMake, Ninja, Git and Python 3.

```
git clone --recursive --depth 1 --shallow-submodules https://github.com/mbed-ce/mbed-ce-hello-world.git gamebox
```

Copy every file from this folder into `gamebox/` (replace `main.cpp` and `CMakeLists.txt`), then:

```
cd gamebox
mkdir build
cd build
cmake .. -GNinja -DCMAKE_BUILD_TYPE=Develop -DMBED_TARGET=LPC1768
ninja
```

Copy `build/GameBox.bin` to the MBED drive and press reset. Mbed CE writes the LPC17xx boot checksum itself.
