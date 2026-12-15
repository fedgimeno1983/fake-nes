# fake-nes

An NES emulator in C. See [SPEC.md](SPEC.md) for the first-version scope and [PROGRESS.md](PROGRESS.md) for implementation status and remaining work.

## Build

Install a C11 compiler and CMake 3.16 or newer, then build the core and tests:

```sh
cmake -S . -B build
cmake --build build
```

The SDL2 frontend is optional and disabled by default. To build it, install SDL2 development files and enable `FAKE_NES_FRONTEND`:

```sh
cmake -S . -B build -DFAKE_NES_FRONTEND=ON
cmake --build build
./build/fake-nes
```

The current frontend opens an empty SDL2 window. The CPU core is under development and is not connected to a console or frontend yet.

The emulator core belongs in `src/core`, public core headers in `include`, the SDL2 frontend in `src/frontend`, and tests in `tests`.

## CPU tests

Run the built-in tests with `ctest --test-dir build --output-on-failure`. To also compare against the Nintendulator trace, obtain `nestest.nes` and `nestest.log` from the [NES test ROM collection](https://github.com/christopherpow/nes-test-roms/tree/master/other), then configure with their paths:

```sh
cmake -S . -B build -DNESTEST_ROM=/path/to/nestest.nes -DNESTEST_LOG=/path/to/nestest.log
cmake --build build
ctest --test-dir build --output-on-failure
```

The trace checks instruction-boundary state and CPU cycle counts. It does not establish full bus-cycle or interrupt accuracy. DMA integration, interrupt edge cases, and unstable unofficial opcode behavior still need validation and implementation as the console bus is built.

For additional instruction and bus-cycle checks, download NES 2A03 JSON files from [SingleStepTests/65x02](https://github.com/SingleStepTests/65x02/tree/main/nes6502/v1) into a directory, then configure with `-DSINGLESTEP_DIR=/path/to/json/files`. CTest runs every `.json` file in that directory using Python 3. These single-instruction vectors do not test interrupt-line timing or DMA.
