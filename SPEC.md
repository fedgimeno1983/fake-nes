# NES Emulator: First-Version Specification

## Goal

Build a readable NES emulator in C. The first version targets NTSC timing and should run games on supported cartridges with video, audio, controller input, and persistent cartridge saves. Favor clear names, straightforward control flow, and small, understandable components.

## Emulation

- **CPU:** Cycle-accurate Ricoh 2A03 core, including official and unofficial opcodes, NES-specific arithmetic behavior, interrupts, bus behavior, and DMA interactions.
- **PPU:** Dot-accurate rendering and timing, synchronized with the CPU, including register behavior and interrupts.
- **Audio:** NES audio channels with SDL2 audio output.
- **Cartridges:** iNES ROM loading; mapper 0 (NROM), mapper 3 (CNROM), and mapper 1 (MMC1), including their banking and mirroring behavior. Persist supported battery-backed cartridge RAM across sessions. Report invalid and unsupported ROMs clearly.
- **Input:** Controller input using the keyboard.

## Architecture

- Use CMake for the build and SDL2 for the initial desktop frontend.
- Keep the emulation core independent of SDL2 so a Qt frontend can be added later.
- PAL timing and a Qt frontend are outside the first-version scope.

## Validation

- Run kevtris's `nestest` ROM in automated mode from `$C000` and compare the complete instruction trace, register state, and cycle counts against the [Nintendulator reference log](https://github.com/christopherpow/nes-test-roms/blob/master/other/nestest.log). See the [NESdev emulator test index](https://www.nesdev.org/wiki/Emulator_tests) for context.
- Add targeted tests for CPU timing, interrupts, DMA, PPU timing, mappers, audio, and save persistence. Use established NES test ROMs where applicable.
- Verify playable operation with representative ROMs for each supported mapper and document known compatibility gaps.

Matching the reference log is an important CPU acceptance criterion, but it does not by itself establish cycle accuracy or cover every hardware behavior.
