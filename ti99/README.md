# Ultima III for the TI-99/4A

A port of LairWare's Macintosh *Ultima III* (the source in this repository) to
the TI-99/4A, built as a bank-switched cartridge.  The game logic is the
original C code, compiled for the TMS9900. Only the parts that depend on the
platform were rewritten: graphics, text, input, sound, files, menus.

Everything for the port lives in this `ti99/` folder; the original files in
the repository are read by the build but never changed.

## Requirements

* **Console**: TI-99/4A with the **32K memory expansion** (required) and a
  **disk controller with DSK1** (to save the game; the game runs without one,
  but cannot save).
* **Cartridge**: `build/ultima38.bin`, a 512 KiB non-inverted bank-switched
  ("378" style) ROM.  Writing to `>6000 + 2*n` selects 8 KiB bank *n*.
  Classic99 recognises the type from the `8` at the end of the file name.

## Building

```
make            # build/ultima38.bin
make run        # start Classic99 with it
make test       # build/test8.bin, a small display/keyboard test cartridge
make clean
make PROF=1     # after make clean: keyboard-poll gap profiler (see below)
make PROF=2     # after make clean: frame counts only, without the gap profiler
```

The keyboard is not interrupt driven (interrupts stay off so they cannot
disturb VDP access).  It is scanned once per video frame inside `TickCount()`,
so long stretches of game logic or drawing must call `TickCount()` now and
then, or short key presses are lost.  In a `PROF=1` build, pressing `=` while
walking shows, in six lines: frame counts per phase of the turn, three to a
line (see `PH_END` in the source; in a dungeon: view draws, their frames,
and the background and wall parts of them); the frames since the last `=`
and the longest stretch since then without a `TickCount()` call, in 9901
timer counts of 21.3 us; the number of tile pattern loads and the
bank:return address where that stretch ended (look it up in
`build/link/u3.elf`); and the last 16 keys the game read.  The stretch is
under 0x0C00 (about 65 ms) in towns and outdoors and about 0x0600 in
dungeons; a key held for less than that can still be missed.  Up to 15 keys
typed ahead are queued.  `,` times 16 calls each of a few drawing routines
(see `ProfBench`).  The gap profiler itself slows every `TickCount()`, so
`make PROF=2` builds the same without it, for frame counts that match the
normal build.  The same
build has a test cheat: `.` followed by four digits `XXYY` moves the party to
(XX, YY) on the current map (in a dungeon too), `.9999` removes every
monster from it, and in a dungeon `.980N` moves to level N.

Tools needed:

* `python3` with Pillow, which converts the Mac resources and images (`tools/gen_assets.py`)
* the **gcc 14 TMS9900 cross compiler** (github.com/mburkley/tms9900-gcc),
  installed in `~/projects/ti99-toolchain/install` (override with
  `make TOOLS=/path`).  Its stock code generator miscompiles byte operations,
  because a byte lives in the high half of a TMS9900 register while gcc assumes the
  low half.  The port needs these local changes to `gcc/config/tms9900`:
  * `TARGET_CAN_CHANGE_MODE_CLASS`: refuse to view a register in a mode of a
    different size when one of the modes is a byte.  This is the main fix.  It
    stops gcc from reading a word register as a byte (or the reverse) when it
    holds the wrong half.
  * The old `REG_OFFSET` heuristics (`tms9900_operand_subreg_offset`) are
    switched off (`tms9900_legacy_subreg_fixups = false`): with the hook above
    they misfired on correct code.
  * `TARGET_LEGITIMATE_COMBINED_INSN`: combine may not create QImode subregs of
    wider registers or paradoxical subregs of QImode registers.
  * The flag-setting (`_cc`) variants of the byte arithmetic patterns finish
    with `movb rN,rN`, so the status bits test the byte and not the whole word
    (otherwise `while (--byteCounter)` never ends).
  * `SHIFT_COUNT_TRUNCATED` is 0, and the `cbranch` insns have proper
    constraints (an internal compiler error otherwise).

  These changes are in `toolchain/gcc-14.2.0-tms9900-ti99port.patch`.  Build
  the toolchain with tms9900-gcc's `install.sh`, then apply the patch in the
  gcc source directory (`patch -p1 < .../gcc-14.2.0-tms9900-ti99port.patch`),
  rebuild with `make all-gcc` in the gcc build directory and copy `gcc/cc1`
  to `install/libexec/gcc/tms9900/14.2.0/cc1`.

## Layout of the port

| Path | What |
| --- | --- |
| `src/boot.asm` | cartridge header and start-up (copies the resident code and data into RAM) |
| `src/tramp.asm` | bank-switching trampoline used for calls between banks |
| `src/lowlevel.asm` | VDP and keyboard access, 9901 timer (profiler) |
| `src/dsr.asm` | minimal DSRLNK for disk files |
| `src/res.c` | resident runtime: keyboard (with a queue latched every frame), timing, ROM resource access, strings |
| `src/sound.c` | sound effects and the music player for the SN76489 |
| `src/tigfx.c` | graphics: bitmap mode, the 11×11 tile map (with per-third pattern caching), text in 5/6/8 pixel fonts, lines, mini map |
| `src/game/*.c` | the game, imported from `../Sources` by `tools/import_src.py` and adapted by hand |
| `src/game/u3ui.c` | TI versions of the Mac dialogs: options, character stats, splash |
| `src/game/u3save.c` | saving and loading on DSK1 |
| `tools/gen_assets.py` | converts maps, tiles, text, monsters and title images into cartridge data banks |
| `tools/gen_music.py` | converts the Mac version's QuickTime music (`Resources/Music/Song_*.mov`) into note streams for the three tone channels and the noise channel |
| `toolchain/*.patch` | the TMS9900 gcc changes described above |
| `tools/bankify.py` | gives each function its own section, packs them into 8 KiB banks, and routes calls between banks through the trampoline |

Memory: data banks 1-21 hold the converted resources and bank 22 the
initialised RAM image; the code is in banks 23-36.  The resident runtime
runs from low RAM (`>2000`); data, bss and the stack are in high RAM
(`>A000-FFFF`).  A call to a function in another bank is written as
`bl @__trampc` followed by the callee's bank and address, so it needs no
RAM; only functions used through a pointer, or called from resident code,
get a 10-byte stub in low RAM.  The code is compiled with
`-fno-function-cse` so that calls stay in that direct form.  About 2.5 KiB
of low RAM is free.  VDP RAM holds a bitmap screen: patterns at `>0000`, colours
at `>2000`, names at `>1800`.

## Playing

Select the cartridge from the TI menu, press SPACE at the title.

* **Main menu**: `R` return to the demo, `O` organise a party (create,
  examine, form, disperse, terminate), `J` journey onward, `A` options
  (sound effects on/off, music on/off, automatic or manual combat).
* **Moving**: `8`/`2`/`4`/`6` or FCTN+E/X/S/D (arrows); `7`/`9`/`1`/`3`
  diagonals.  In dungeons `8` advances, `2` retreats, `4`/`6` turn.
* **Commands**: the letter keys, as in the original (`A`ttack, `B`oard,
  `C`ast, `D`escend, `E`nter, `F`ire, `G`et, `H`and, `I`gnite, `J`oin,
  `K`limb, `L`ook, `M`odify order, `N`egate, `O`ther, `P`eer, `Q`uit & save,
  `R`eady, `S`teal, `T`ransact, `U`nlock, `V`olume, `W`ear, `Y`ell, `Z`tats).
* FCTN+9 (BACK) cancels prompts.

**Saving**: `Q` (outdoors) saves the whole game to `DSK1.U3ROST` and
`DSK1.U3SOSA`; leaving *Organise* saves the roster.  At power-up a saved game
on DSK1 is loaded automatically.  As in the original, the moon phases are not
saved: they start at (4)(4) each time.

## On real hardware

The port has only been run in Classic99 (with its files-in-a-directory disk
emulation), not on a real console.  What it assumes:

* **Cartridge loader**: one that maps a 512 KiB non-inverted bank-switched
  ("378") image, such as a FinalGROM 99; the `8` at the end of the file name is
  the usual way to say which type it is.
* **VDP timing**: every loop that reads or writes VDP RAM runs from the 32K
  expansion or the cartridge ROM, whose 8-bit bus with wait states keeps
  successive byte accesses several microseconds apart.  Copying these
  routines into the 16-bit scratchpad RAM to speed them up would need delays
  added, or bytes could be lost during the active display.
* **Disk controller**: it is expected to keep its VDP buffers from `>37D8` up,
  as the TI controller does at power-up (three files).  The screen's colour
  table ends at `>37FF`, so those 40 bytes are shared: the game saves the
  controller's copy at boot and swaps the two around every disk access.
  `>3800`-`>3FFF` is left to the controller.  A controller (or a
  `CALL FILES` setting) that reserves more VDP RAM would overwrite part of
  the colour table and corrupt saves.
* **Frame rate**: timing comes from the VDP's frame flag, so on a 50 Hz
  (PAL) console the music, animations and key repeat run at 5/6 speed.
* **Keyboard**: polled once a frame with interrupts off; a key held for less
  than about 60 ms while the game is busy drawing can still be missed.

## Differences from the Mac version

* Graphics are redrawn for the 256×192 TMS9918A screen: 16×16 tiles, an
  11×11 map window, a side panel in a 5 pixel font, line-drawn dungeons, and
  colours limited to two per 8 pixels.
* Music: the Mac version's ten songs, played on the sound chip's three
  square-wave channels (songs with four or five notes at once keep the
  melody and bass and drop an inner voice; notes below 110 Hz move up an
  octave).  Song 8's drum part is played on the noise channel.  A sound
  effect takes over one music channel while it plays.
* Sound effects are short tone/noise sweeps, not the Mac's samples.
* The Mac-only "new" interface (mouse, preferences window, Diorama, the
  character editor) is left out; the classic Apple II-style interface is
  used throughout.
* Ztats is a full page over the map (name, class, ratings, MP, HP, experience,
  food, gold, torches, gems, keys, powder, cards and marks, weapons and
  armour); any key returns.  The Mac's window with its equip buttons is not
  ported.
