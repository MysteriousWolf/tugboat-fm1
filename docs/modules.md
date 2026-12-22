# Modules: engines and effects as plug-ins

**State: a prototype, off by default** (`FELUCCA_MODULES=1 ./build.sh`). The base can find, check and run modules. It
cannot install them yet: the SysEx commands and the editor's part below are design. Whether the FM-1 runs code from the
plain part of its flash is **not known**; the experiment at the end answers it.

| | |
|---|---|
| `firmware/src/module.h` | the ABI: the head, what a module gets and gives |
| `firmware/src/module.c` | the base's side: scan, checks, registration |
| `firmware/modules/` | `module_sdk.h`, `vps.c` (the engine VPS again, as a module), `ring.c` (a ring modulator insert) |
| `tools/build_module.py` | builds `build/modules/NAME.tbm`; `place()` moves a module to another address |
| `tests/module_test.py` | the tests; part of `tests/run_tests.sh` |

## The approach

A module is one position-dependent image with its relocations kept at its end. The installer moves it to a free place,
and from then on it runs in place, in flash, without a loading step and without RAM for its code.

If the CPU cannot run code from the plain flash, the same file is linked for a 20 KB RAM window instead and the base copies
it there at start-up. Then only about 8 to 10 small engines fit at a time. The file format, checks and tests are the same.

## The file

64 bytes of head, little endian, then code and constants, then the relocations.

| at | field | |
|---|---|---|
| 0 | magic | `TMOD` |
| 4 | abi | u16, `MOD_ABI` |
| 6, 7 | kind, id | 1 engine, 2 insert, 3 send, 4 stereo; its number |
| 8 | layout | a hash of the shared structs' sizes and offsets |
| 12 | need | the size of the table it needs from the base |
| 16 | size | all of it |
| 20 | link | the CPU address it is linked at |
| 24 | desc | the address of its description |
| 28 | ram | bytes of state |
| 32, 36 | version, name | u32; 11 characters and a 0 |
| 48 | nrel | relocations: the last `nrel` u16, each an offset / 2 of a 32-bit address |
| 52, 56 | crc, hcrc | CRC-32 of the body; of the head's first 56 bytes |
| 60 | state | `FFFFFFFF` being written, `FFFF0000` on, `0` removed |

The state only ever clears bits, so it changes without an erase. The build finds the relocations by linking twice at two
addresses and checks them against a third link. It refuses a module with writable static data.

## The ABI

**A module gets** `mod_host_t` at the fixed address 0x02000200: a version, a size, the shared tables (SINE, TANH, SVF_G,
PITCH_OCT, LEVEL, LFO, envelopes) and `arena()`. Entries are only ever added at the end. Small DSP helpers are compiled into
each module (`dsp.c`), so a call never crosses the border inside the sample loop.

**An engine gives back** `mod_engine_t`: the `engine_t` every built-in engine has, plus what the base today knows about
engines by name: may it render on both cores, which state a retrigger keeps, UNISON's start phases, preset levels.

**An effect gives back** `mod_fx_t`: a name, three parameters A B C, how long it rings on, and `run()`.

| kind | in | out | where |
|---|---|---|---|
| insert | the part, mono | in place | after DIST, as the INSERT types today |
| send | the send bus, mono | added to left and right | next to chorus, delay, reverb |
| stereo | left and right | in place | the master, after the sends |

All give the wet signal only; the base does MIX, the fades and the switching. The prototype takes inserts only.

ABI 0 is experimental: a module belongs to one firmware release, and the layout hash refuses all others. ABI 1 is to be
frozen later. Before that, `track_t` must leave the interface: the module should get its eight values, the pitch and the
modulation in a small block of its own, or every new common parameter would end all modules.

## The rack: what stays in the base

| stays | why |
|---|---|
| hardware, both cores, USB, MIDI, the update | without them a unit cannot be repaired |
| storage, the editor protocol, the module loader | they install the modules |
| voices, envelopes, LFOs, matrix, the filter, the mixer, the limiter | timing and loudness; every engine uses them |
| UI, sequencer and arp | one way to play every engine |
| one engine (ANALOG, 3.6 KB) and DIST | a unit without modules, or with modules off, still plays |

Everything else can leave, one at a time. DRAWBAR and FORMANT first: nothing in the base mentions them. HYBRID, FMX, FM6
and WAVE last: they have their own pages, patch banks and editor commands in the base. WAVE also needs 64 KB of RAM.

**Default rack:** what the firmware has today. A package brings the base and that rack, so nobody loses a sound on an
update. Removing is the user's choice. That rack only fits once MODULES has grown (below): until then the big engines
(FMX, SAMPLE, VECTOR, TERRAIN, HYBRID) stay built in, and the small ones leave first.

## Sizes

Built-in, bytes of code and data, from the default build's ELF (JieLi). They are estimates: shared helpers are counted
where the compiler put them.

| engine | | engine | | engine | |
|---|---|---|---|---|---|
| FMX | 34506 | WAVE | 4332 | LOFI | 2454 |
| SAMPLE | 27058 | MACRO | 4034 | STRINGS | 2442 |
| VECTOR | 24182 | TRIO | 4024 | JUNO | 2316 |
| TERRAIN | 18024 | WSEQ | 3760 | PHASE | 1996 |
| HYBRID | 13992 | ANALOG | 3568 | VPS | 1860 |
| PHYS | 10631 | FORMANT | 3137 | ACID | 1816 |
| FM6 | 8373 | DIGITAL | 3098 | | |
| GRAIN | 4936 | NOISE | 3054 | **all 23** | **186309** |
| | | DRAWBAR | 2716 | | |

WSEQ uses FMX's wave tables and GRAIN uses SAMPLE's samples: as modules each needs its own copy, or the tables stay in
the base.

| effect (LLVM, `-Os`, one object) | flash | RAM |
|---|---|---|
| chorus, delay, hall reverb (`fx_buses`, taps) | 2.9 KB | 4 + 64 + 19 KB |
| plate | 2.0 KB | 37 KB |
| phaser, flanger and the other swept inserts | 0.9 KB | 512 B a part |
| drive inserts | 0.9 KB | (shared) |
| JUNO chorus | 0.9 KB | 1.6 KB |
| master EQ and compressor | 1.5 KB | small |

As modules: VPS 2124 B (LLVM), 2220 B (JieLi); RING 396 and 440 B. That is about 0.3 KB more than VPS costs built in.
The base with the switch on: **+3840 B flash (LLVM), +3808 B (JieLi)**, +560 to 580 B of RAM and the 20 KB window, which
lies in SRAM that is free today.

**How many fit:** 124 KB are usable (the first sector holds the package's mark). The 18 engines other than FMX, SAMPLE,
VECTOR, TERRAIN and HYBRID need about 77 KB as modules. That leaves about 47 KB: for FMX, or VECTOR and TERRAIN, or SAMPLE
and HYBRID. All 23 need about 195 KB and do not fit today.

**Growing:** when engines leave the program (434 KB now, about 250 KB without any), MODULES can start lower. Its upper end
stays, so installed modules stay where they are. The border is also the one between encrypted and plain flash. It is
`FM_MODULES`, one constant which the base sets at every start, and the loader that writes a package comes with that package.
So a new layout number is enough. Two rules: move the border only in a release whose program already ends below it, and
let the loader blank the freed sectors. After going back to an old, larger program its CRC checks find the overwritten modules.

## Places, installing, removing

A module starts at any 256-byte flash page, so on average 128 bytes are lost. At start-up the base scans the area.

| SysEx command (design, no numbers given yet) | |
|---|---|
| `MOD_LIST` | ABI, layout, free pages, limits, then each module: place, size, kind, id, name, version, result code |
| `MOD_BEGIN` kind, id, size, state bytes | the base picks blank pages and answers the address to link for, or why not |
| `MOD_DATA` offset, bytes, CRC | programs blank pages only, reads them back |
| `MOD_END` | runs all the checks of the start-up; only then sets the state to on |
| `MOD_DEL` place | sets the state to 0 |
| `MOD_GET` place, offset | reads a module back, for a backup or TIDY |

The song must be stopped, as for storing samples. A change takes effect at the next start: nothing is swapped under a
sounding voice.

**Gaps.** Removing never erases, so it cannot hurt a neighbour. The space comes back with TIDY in the editor: it reads all
modules out and keeps them in the browser, erases from the first gap on, and writes them back closer together, relocated. If
the power goes, modules are missing until the editor is opened again. The base and all sounds are untouched.

## What can go wrong

| case | what happens |
|---|---|
| damaged, or the write was cut off | a CRC or the state is wrong: not started, shown with its reason |
| another ABI or other structs | refused; the editor offers the module for this firmware |
| a wrong description (a pointer outside the module, a value out of range) | refused at start-up |
| two with one number | the first one counts |
| a crash in a module, or in what it called | the crash record names its address: that module stays out until power-off |
| the last start did not stay up for 30 s | no module runs this time; after two, the USB recovery as today |
| a module that writes over memory | **not contained**: there is no memory protection between it and the base |

The checks find accidents, not attacks: a module is code with full access. The editor should offer only modules from this
project, and say so for any other file.

## Identity

A module's number is what sounds store: the engine byte, or the INSERT's TYPE. A number belongs to one engine for good.
Today's engines keep 0 to 22 when they become modules, and the inserts 0 to 11. New ones get the next free number, listed
here; a number is never used again. Order, place and time of installing do not matter. A base that has a number built
in refuses a module with it.

The prototype uses engine 23 to 26 and insert 12 to 13. **These are for testing only** and move if a built-in engine takes 23.

A sound whose module is missing is silent and shows **NO MODULE**. It keeps all its values, so it is back when the module
is. The editor should name the module from its number and offer to install it.

## RAM

| who | may use | checked |
|---|---|---|
| engine, each voice | `voice_t.ph[]` and `.s[]` | by the layout hash |
| engine, each part | the arena, 8592 B, shared by all engines | `ram` in the head, at install and at start |
| insert | 512 B a part | the same |
| send, stereo (design) | a buffer the base owns, chosen by size; one large effect at a time in each place | the same |

No static data, no heap. `arena()` returns the part's memory, cleared when the engine changes. That a module stays within
what it declares is not checked when it runs.

## A module's own pages

**Declared, not drawn by the module.** A module can bring a list of pages: a title, a widget, which of its values the
widget shows, and what the white keys do. The base draws them and handles knobs and keys.

- Widgets: knobs, bars (drawbars), ADSR, filter curve, waveform, matrix (FM operators), meter.
- Keys while the page is open: PLAY (notes, as always), PICK (a key selects a control), SET (a key sets the picked one).
- No list: the standard two pages, as today.

So no module code runs for the screen: nothing to crash, one look for all, and a new design of the base reaches every
module. The cost: a new kind of picture needs a new base. A widget the base does not know makes it refuse the module today;
ABI 1 should show the standard page instead. The prototype checks the list and does not draw it.

A drawing callback can be added later as a new entry of the table. It would run in the main loop only, never in the audio
interrupt, and a crash in it is found by the same crash record.

## Tests

```sh
./build.sh && tests/module_test.py            # needs the pi32v2 LLVM and ~/.pi32v2-isa; about 3 minutes
tests/module_test.py --host                   # without the simulator: seconds
```

- Damaged files: every single bit flipped, every cut-off length, wrong fields with right CRCs, random flash.
- VPS as a module against the built-in VPS: the same samples, all presets, POLY, UNISON and SPREAD, on the host.
- The pi32v2 modules of both compilers in the simulator, run in place, at another page and from RAM: the host's samples.

The simulator runs code from any address. It says nothing about the open question.

## The hardware experiment

**Not run yet.** Does the CPU run code from the plain window? A data read there gives the plain bytes; an instruction
fetch might not.

The test writes **no flash of its own**. `rts` is the halfword `0x0080`, and the 16 shipped wavetables hold it 34 times
by chance. The console command `plainexec` (`firmware/hal/fm1_plainexec.h`) finds these places and calls them, with
interrupts off and the PC limit just behind each one. If the CPU fetches what a data read shows, the call returns its
argument. In the simulator all 34 do.

1. Save a backup in the editor. Build `FELUCCA_PLAINEXEC=1 ./build.sh` and install it as a normal update. That writes the
   program, as every update does.
2. Let it run for a minute, then open the serial console. `crash` should say there is no record.
3. `plainexec 1`, then `plainexec 5`, then `plainexec 100`. Note all numbers.
4. Install the normal build again.

| result | meaning |
|---|---|
| `called` as asked, `wrong 0` | code runs from the plain window. `warm_1000_ticks` is the time of 1000 cached calls (24 MHz) |
| `wrong` above 0, or a restart; `crash` shows a pc near 0x020AF000 to 0x020D7000 | it does not: use the RAM window |
| `found 0` | the tables were replaced: restore table 0 to 15 in the editor |

Risk: if the fetch is decrypted, up to about nine wrong instructions run before the limit stops them. They will most likely
end in a restart, which leaves the flash as it was. That one of them would hit a flash register is very unlikely but cannot
be excluded, so do it with the backup and the REC rescue at hand.

The second core and a freshly written module are the next test, once the install commands exist. It writes sector 0x94000
only: read it first with `flr`, and erase it afterwards. A leftover of older firmware there is not needed by anything.
