# Cannoli 5R Mini: guide for AI agents

Cannoli 5R Mini is Sal Mancuso's (W6SAL) custom firmware for the Baofeng UV-5R Mini, forked from Open UV-5R Mini v1.0.26 (commit `9637753`). Read this file first. Where anything below conflicts with `AGENTS.md`, this file wins.

## The project

- Target radio: UV-5R Mini, **NRFB**, stock **V0.05**, hardware **V1.7**. (Upstream's main target is NRF; ours is NRFB V0.05.)
- MCU: JieLi AC695N (pi32v2 core, not ARM). RF chip: Beken BK4819. LCD: ST7735S, 128x128.
- Goal: a firmware other hams can download and flash. The feature list lives in Sal's spec and in `README.md`.

## Cannoli rules

1. **Stock hardware only.** Every feature must work on an unopened, unmodified radio. Anything that needs a solder mod (for example the RX-WIRE mod in `docs/RX-WIRE.md`) is out of scope, and goes in the README's "Not possible on this hardware" table. M17 is out for this reason.
2. **Licence.** Cannoli is MIT + Commons Clause + credit (`LICENSE`). Upstream code keeps its own licence (`LICENSE.md`). Never copy code from GPL projects (for example jakegarrett13-afk/UV-5R_MINI_RADIO_MOD, OpenRTX, libm17); read them only. Apache-2.0 and MIT code is fine with its notices, recorded in `docs/THIRD-PARTY.md`.
3. **Guinea Pig first.** Every build is tested on Sal's test radio before anything else. Never tell Sal a build is safe to flash.
4. **Ask before writing code.** Get Sal's explicit OK before writing, building or changing code. Preserve working code; add only what was asked; no rewrites or restructuring unless he asks.
5. **Functions over classes.** Plain functions and structs. (C makes this easy; keep it that way in any Python tools too.)
6. **Credentials** go in dedicated key files, never environment variables.
7. **One step at a time.** When giving Sal instructions, give the first step only and wait for him to confirm it worked.

## Safety rules kept from upstream (don't break these)

1. Never commit Baofeng's code or anything derived from it (stock `.ufw`, unpacked files, disassembly, lifted C, patched images). They live in git-ignored `firmware/` and `build/`. Facts (addresses, register values, pin maps) are fine.
2. Never flash anything to a radio for Sal.
3. Never cross NRF and NRFB. Nothing made for one goes on the other.
4. Transmit stays inside the bands in the TX authorization table (ships with 144-148 and 420-450 MHz).
5. Never erase or write the RF calibration (external flash `0xF000`), `PRCT` outside the app area, or `VM` (except the update loader's slot, which the update mode handles).

## Technical reference

`AGENTS.md` is upstream's guide: build commands, where things are, key hardware facts, checks before committing, pitfalls. Use it for technical detail. Its contribution process (labels, protected paths, upstream release flow) does not apply to Cannoli.

## Local files (git-ignored, never push)

- `handoff.md`: running session notes; update it every three exchanges.
- `reference/`: read-only clones of the reference repos.
- `backups/`: Sal's CHIRP images and saved firmware builds.
