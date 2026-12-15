# First-version progress

This is the current feature tracker for [SPEC.md](SPEC.md). Update the relevant entries and validation results whenever implementation work changes the project's status. “Implemented” does not imply hardware accuracy has been fully verified.

Last updated: 2026-12-15.

## Build and architecture

- **Implemented:** C11/CMake project, optional SDL2 executable (enable with `-DFAKE_NES_FRONTEND=ON`; disabled by default), separate `nes_core` library, CTest setup, and directories for the core, frontend, headers, and tests. SDL2 is required only when building the frontend.
- **Validated:** The default build configures and builds with SDL2 package discovery disabled; CPU tests and the `nestest` reference comparison pass. The frontend-enabled configuration also builds successfully and passes CPU tests.
- **Remaining:** Connect the core to a complete console bus and the frontend; maintain a frontend-independent core.

## CPU — in progress

- **Implemented:** Cycle-stepped Ricoh 2A03 core with a callback-based bus, reset sequence, opcode decoding, addressing modes, official and unofficial instruction operations, IRQ/NMI polling and entry, and NMI vector hijacking of IRQ and BRK. Decimal arithmetic is disabled as on the NES CPU.
- **Validated:** The CPU matches all 8,991 instruction-boundary entries in the Nintendulator `nestest` log, including registers and CPU cycle counts. A reusable SingleStepTests runner passed 70,000 NES instruction vectors for opcodes 00, 1E, 40, 69, 6C, BD, and D0, comparing registers, memory, and individual bus cycles. Focused tests cover reset, indexed page crossing, read-modify-write bus accesses, IRQ/NMI entry, interrupt polling, and NMI vector hijacking and its cutoff. The build and tests previously passed with address and undefined-behavior sanitizers; leak detection was disabled because it could not run in the environment.
- **Remaining:** Integrate and test DMA stalls with the console bus; verify interrupt polling, edge cases, and vector hijacking against hardware timing tests; validate unstable unofficial opcodes and halt behavior; expand bus-cycle and hardware test-ROM coverage. Trace agreement alone does not establish full cycle accuracy. The CPU is not yet connected to the SDL2 frontend.

## PPU — not started

- **Remaining:** Implement dot-accurate rendering and timing, registers, interrupts, and synchronization with the CPU; validate with timing and rendering tests.

## Audio — not started

- **Remaining:** Implement NES audio channels, timing, and SDL2 audio output; add audio tests.

## Cartridges and memory — not started

- **Remaining:** Implement the console memory bus, iNES loading, NROM (mapper 0), CNROM (mapper 3), MMC1 (mapper 1), banking and mirroring, invalid/unsupported ROM reporting, and persistent battery-backed RAM. Add mapper and save-persistence tests.

## Frontend and input — in progress

- **Implemented:** SDL2 application opens an empty window and handles window close.
- **Remaining:** Load ROMs, connect the console and video/audio output, and implement keyboard controller input. Verify representative games for each supported mapper.

## Deferred beyond version one

- PAL timing and a Qt frontend.
