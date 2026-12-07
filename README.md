# gb-emu

Game Boy emulator written in C++ (work in progress).

## Status
- ~60 opcodes implemented (LR35902 CPU), including the CB prefix
- Missing: flags N/H, timing, full PPU, sound

## Build
Open in Visual Studio 2022 and build (x64).

## Usage
Run with the path to a .gb ROM as an argument.

## First Successful Test 🎉

Successfully passed 01-special!

![First Test](first-test.PNG)

## Tests

| Test | Description | Status |
|---|---|---|
| 01-special | Initial CPU instruction test | ✅ Passed |
