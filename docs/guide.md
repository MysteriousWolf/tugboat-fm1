# Tugboat guide

Tugboat turns the FM-1 into one deep synthesizer: one sound at a time (two with LAYER, SPLIT or MULTI), like the
original firmware. The [website](https://tugboat-synth.github.io/tugboat-fm1/#controls) has the same map, interactive.

## The basics

| To… | Do this |
| --- | --- |
| Pick a sound | Turn **PRESETS** |
| Jump to pads, basses, leads… | Turn **ALGORITHM** |
| Change the sound quickly | On the main screen (**HOME**), the four knobs play its key controls |
| Open a menu | Tap its button (FX, EDIT, ENV, LFO, SEL, ARP, SEQ, GLO, SAVE) |
| Next page of a menu | Tap the same button again, or turn **SELECT** |
| Change a value | The four knobs change the four values on the screen |
| Keep a sound | **SAVE** → USER |
| Change octave | **OCT−** / **OCT+** (both together: back to the middle). Under a TUNING of 2..26 notes a period (SLENDRO, PELOG, 19 and 24-EDO, a USER scale) they move that many notes. |
| System settings | Hold **HOME** for the MENU |

What you play is saved automatically and comes back after a power cycle.

## Controls

| Control | Tap / turn | Hold |
| --- | --- | --- |
| **SELECT** | Next / previous page; on HOME: the tempo | |
| **ALGORITHM** | Another kind of sound | |
| **PRESETS** | Browse every sound | |
| **KNOB 1–4** | The four values on the screen | |
| **HOME** | The main screen: sound, engine, scope | MENU (system, ABOUT, 2nd core, factory reset) |
| **FX** | Effects pages | |
| **EDIT** | The sound's pages | Erase notes; with OCT− / OCT+: undo / redo |
| **ENV** | Envelope pages | |
| **LFO** | LFOs, matrix, MOD SEQ | |
| **SEL** | Scale and chord pages | Key and chords on the keys |
| **ARP** | Arpeggiator pages | Note repeat |
| **SEQ** | NOTES (piano roll) | The 16 steps on the keys |
| **GLO** | Tempo, master, tuning, MIDI, system | Fill (key 9), tap tempo (key 16), level |
| **SAVE** | Presets, your presets, tools | |
| **PLAY** | Start / stop the pattern | |
| **REC** | Record into the pattern | Clear the pattern |

## Menus

| Button | Pages |
| --- | --- |
| **FX** | FX (sends) › FILTER (and its model) › INSERT › INSERT 2 › DLY › DLY 2 (mono, ping-pong, tape) › REVERB (room, plate, hall, shimmer) › CHORUS › EQ+COMP |
| **EDIT** | EDIT 1 › EDIT 2 (the engine's own values) › ENGINE (ENG picks an engine; TYPE another kind of it, keeping your sound) › VOICE › VOICE 2 › VOICE 3 › MACROS › LAYER › LAYER 2 › MORPH › RANDOM › UNDO. FMX sounds add OP, OP 2, OP ENV, ROUTE, FMX, STORE |
| **ENV** | ENV › ENV DEST › ENV 2 › ENV 2 LOOP |
| **LFO** | LFO › LFO DEST › MOD › LFO 2 › LFO 3 › MATRIX › MOD SEQ › MOD SEQ 2 |
| **SEL** | SEL (key, scale, chord) › SEL 2 (transpose, strum, voice leading) |
| **ARP** | ARP › ARP 2 › SPICE |
| **SEQ** | NOTES › PATTERN |
| **GLO** | GLOBAL › MASTER › TUNING › SYSTEM › MIDI › MIDI 2 |
| **SAVE** | PRESETS › USER › TOOLS |

## The sequencer

- **SEQ tapped** opens NOTES, the pattern as a piano roll. KNOB 1 picks a note, KNOB 2 its pitch, KNOB 3 its length,
  KNOB 4 its force. PRESETS zooms. Play keys (or a MIDI keyboard) to write the step. Tap EDIT to delete the note.
  Hold OCT+ for the note's options (slide, nudge, fill, move, copy, delete).
- **SEQ held**: the 16 steps are on the keys. Hold a step: KNOB 1 note, 2 velocity, 3 ratchet, 4 nudge.
- **REC** records what you play. Hold REC to clear the pattern.

## HYBRID, the flagship engine

Three oscillators (saw, pulse, triangle, sine, morph, supersaw, FM, sync, fold, noise), two filters in series, parallel
or split, two extra envelopes and LFOs per voice, and a 16-slot matrix. On the FM-1, EDIT gives CUT, RES, FENV, the
patch, and four macros M1–M4. Everything else is in the editor's **Sound** tab, live while you play.

## MIDI

Pitch bend, mod wheel (CC 1), expression (CC 11), sustain (CC 64), aftertouch and MPE work on every engine. CC 16–19
play the four macros; program changes pick sounds. GLO → MIDI sets the input channel (OMNI by default), output channel,
bend range and local control. The full list: [midi.md](midi.md).

**Bluetooth** (new, tried on one FM-1 with a Mac): hold HOME → MIDI → BLUETOOTH ON, then switch the FM-1 off and on. The menu
shows its name, TUGBOAT and four digits. Then connect to it:

- **Mac**: Audio MIDI Setup → Window → Show MIDI Studio → Bluetooth → Connect.
- **iPhone, iPad**: in the music app's own Bluetooth MIDI list, not in Settings.
- **Android, Windows**: in the music app, or with a Bluetooth MIDI helper app.

The web editor works over it too, slower than over the cable. Updates always need the cable. If the FM-1 does not start
well with Bluetooth on, it starts the next time without it. A computer that refuses to connect again: remove the FM-1
there, then connect anew.

## The editor

[Open it](https://tugboat-synth.github.io/tugboat-fm1/webapp/editor/) in Chrome or Edge, press **Connect**. Tabs:
Sound (every parameter, HYBRID and FMX patches, DX7 banks, MOD SEQ, tunings), Sequencer, Library, Wavetables, Backup.
No FM-1? [Play it in your browser](https://tugboat-synth.github.io/tugboat-fm1/webapp/editor/?mock=1#fm1): the real firmware on a 3D FM-1, with sound, and the editor connected to it.

## More voices

8 voices by default. A 12 or 16 voice build uses both processor cores: `NVOICE=12 ./build.sh`. GLO → SYSTEM shows the
CPU load (CPU, LATE, PEAK). If a unit misbehaves on two cores: hold HOME → SYS → 2ND CORE OFF.

## Troubleshooting

- **Install fails**: leave the FM-1 switched on, replug the cable, press Install again. If it was switched off in the
  middle, switch it on and try the same: the update loader should start again (tested in simulation only). Dark
  screen? See the next line.
- **The FM-1 won't start**: hold OCT− while switching on for USB rescue. If that fails too, recovery needs
  [FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter).
- **No sound**: turn up the volume knob, then pick another sound: a sound load (and every power-on) undoes a level
  turned to 0 (GLO held + KNOB 1, or CC 7 from a controller). GLO → MIDI → LOCAL must be ON. Still nothing: a factory
  reset.
- **Factory reset**: hold HOME → SYS → FACTORY RESET, OCT+, then OCT+ again to confirm (OCT− cancels). It erases your
  settings, projects, user presets and FM6 patch bank, then restarts. Your samples, wavetables and the hardware
  calibration stay. Back up first in the editor's Backup tab.
- **A crash screen (FELUCCA CRASH)**: it stays 10 seconds. Take a photo and
  [report it](https://github.com/tugboat-synth/tugboat-fm1/issues).
- **Crackle or noise**: tell us the sound, whether it stops with the reverb at 0 (FX → FX: REV), and what GLO → SYSTEM
  shows (LATE climbing means the CPU is overloaded).

## Going back

- **Official firmware**: on the [installer page](https://tugboat-synth.github.io/tugboat-fm1/webapp/editor/#install),
  "Go back to the official firmware", with M-VAVE's FM-1.fwsc (V16 only: V15 does not bring
  its factory sounds along). Back up first: the official firmware can't open Tugboat's sounds, and Tugboat erases its
  own data just before the official firmware goes in. M-VAVE's M-UPGRADE works too.
- **"FAILED -5" (M-UPGRADE: "error -5")**: the official package would replace the FM-1's boot area with a different
  one, which Tugboat allows only from V15's to V16's. Use the V16 file (or the official version the FM-1 had before
  Tugboat). If it still fails, the boot area is from another version: use the official web flasher at
  [The Firmware Hub](https://thefirmwarehub.com/) or [FM-1-transporter](https://github.com/kurogedelic/FM-1-transporter),
  and [report it](https://github.com/tugboat-synth/tugboat-fm1/issues) with the version the FM-1 shipped with.
- **SLOOP**: install it with its own installer. Your presets and settings stay; HYBRID sounds play another engine there.

## Checking a build on a real FM-1

See [hardware-tests.md](hardware-tests.md).
