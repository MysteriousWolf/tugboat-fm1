# Checking a build on a real FM-1

The host tests cover the code; these checks need the hardware. Note the step number and what the screen shows (a
photo helps), and [report it](https://github.com/tugboat-synth/tugboat-fm1/issues).

## 26.1: sound, USB and MIDI

1. Power on with the volume knob low: no loud start, no pop; the sound rises over a third of a second.
2. Pick 808 BOOM and RHODES, turn FILTER (EDIT, the track filter) to a high-pass, play short notes: no click at the
   end of each note. Same with the filter off.
3. FMX EP and a WSEQ sound with SAW: play from A3 up to C7: no sudden dull step above A4. Note the CPU on a 6-note
   chord high up (the new tables cost up to 20 % more there).
4. Reverb ROOM, SIZE 127: play, stop, wait 10 s: the scope settles on the centre line.
5. macOS 15: the FM-1 is an audio input in Audio MIDI Setup and records. The MIDI port reads Tugboat. Windows,
   iPad and the installer / editor pages still connect.
6. Turn LEVEL to 0 (GLO held + KNOB 1), power-cycle: the sound is back.
7. MENU > SYS > FACTORY RESET: OCT+, wait, OCT+: it restarts as new; samples stay.
8. MIDI into the TRS jack from a keyboard (an Akai MPK mini): notes, pedal, bend; with SYNC on TRS, the clock sets
   the tempo and the transport buttons start and stop the arp / sequencer (MMC too). Hold a chord through a burst
   of CCs: no stuck notes.
9. A unit last on stock V15: the installer's "Return to the official firmware" with V16 succeeds.
10. Updating from 26.1-beta3 or older (save a backup first): settings, the current sound, user presets, the FM6 bank and
    USR1 to USR4 are all there after it.
11. Editor, Wavetables: replace table 3, play it, power-cycle (still yours), Restore. Install the same package again:
    a replaced table stays.
12. After "Return to the official firmware": V16 starts with its own sounds, no strange presets or sequences.

## 26.1: Bluetooth

Steps 2 and 3 and notes from a Mac: done on one FM-1 (2026-12-22). Do these last, with a backup saved. If the FM-1 freezes at power-on it restarts by itself, without Bluetooth.

1. BLUETOOTH OFF: power on and off three times: all as before.
2. HOME held → MIDI → BLUETOOTH ON (RESTART shows), leave the menu, wait 5 s, switch off and on. It starts as usual, with no
   pop; the menu shows TUGBOAT and four digits.
3. A phone or Mac finds that name and connects; the menu shows CONNECTED.
4. Play the FM-1 from it, and it from the FM-1, for five minutes. Listen for crackle; note LATE in GLO → SYSTEM.
5. Hold a chord from the computer and switch its Bluetooth off: the notes end.
6. Switch both off and on: it connects again. Leave it connected for an hour.
7. The web editor over Bluetooth, without the cable: Connect, turn some knobs, save a backup.
8. Save a sound while connected: the link holds.

## CPU load and both cores

The FM-1 must be connected by USB, otherwise the CPU box shows the USB state.

1. Hold HOME → **SYS** → **2ND CORE**: it should read **ON**, without **NOT RUNNING**.
2. Pick the **TUGBOAT** sound, go to **GLO → SYSTEM**: the fourth box cycles **CPU**, **LATE** and **PEAK**.
3. Hold 8 notes and note CPU and PEAK. Then MENU → SYS → **2ND CORE OFF** and measure again. Set it back **ON**.
4. Repeat with **POLY PAD**, **TRANCE**, an FMX sound (**FMX EP**) and **ENSEMBLE**.
5. Turn SPREAD to 127 (EDIT → VOICE 3), the reverb to SHIMMER, the delay to TAPE; play 8 notes. Turn BRITE and SPACE
   (EDIT → MACROS) while a chord is held: no clicks.
6. Save a user preset, power-cycle, load it: everything should be there.
7. If PEAK stays under ~70 % and LATE does not climb, try a 12-voice build (`NVOICE=12 ./build.sh`), then 16.

## Sequencer: 1. The NOTES page (SEQ tapped)

1. Make a short pattern: a bass with a long note and a chord (SEQ tapped, play notes on the keys: each chord or note goes into the step under edit, then the next step).
2. The page is called **NOTES**: the notes are bars as long as they last, the note under edit is outlined in white with its name, a line moves while playing.
3. **KNOB 1** walks from note to note; on a chord, its notes one by one (PITCH shows 1/3, 2/3...); it skips a long note's ties.
4. **KNOB 2** changes the pitch of that note only. **KNOB 3** makes it longer or shorter. **KNOB 4 FORCE**: GHOST (dark), SOFT (hollow), NORM, HARD, ACC (a white cap); you hear the difference when it plays.
5. **PRESETS** zooms: 8, 16, 32, 64 steps. The sound does not change.
6. **EDIT tapped** deletes the note under edit (a chord keeps its others); **EDIT + OCT-** brings it back.
7. **OCT+ tapped**: the keyboard octave, as before. **OCT+ held** half a second: the note's sheet (SLIDE, NUDGE, FILL, MOVE, COPY, DELETE). KNOB 1 picks the row, KNOB 2 sets it, OCT+ does it, OCT- closes.
8. **MOVE** + KNOB 2: the note moves a step per detent; against another note: *NO ROOM*. **COPY** + OCT+: a copy right after it. **DELETE** + OCT+: the note goes.
9. With a **MIDI keyboard**: on the NOTES page, a chord played on the keyboard writes the step, letting go moves on.
10. MENU (HOME held) > **SEQ** > **STEP ADVANCE OFF**: play a wrong chord, let go: the cursor stays; play the right one: it replaces it. Power off and on: OFF is kept. Set it back to ON.

## Sequencer: 2. EDIT, ARP and GLO held (layers again)

1. **EDIT held**: the ERASE screen. Stopped, EDIT + a key: that note leaves the whole pattern. Playing, hold EDIT + a key for a bar: it leaves the steps the playhead passes.
2. EDIT + **KNOB 1** SHIFT (the pattern one step later / earlier), **KNOB 2** LENGTH (x2 / half), **KNOB 3** TRANSPOSE. EDIT + **OCT-** undo, **OCT+** redo.
3. **ARP held** + a key, playing: the note repeats on the grid (ARP + KNOB 1: the rate). While recording, the repeats are written as ratchets.
4. **GLO held**: key 9 held = a fill (steps set to FILL in the sheet play, NO FILL steps are silent); key 10 = the next bar is a fill; key 16 = tap tempo; KNOB 1 = the sound's level. Keys 1 to 8 do nothing.
5. **SEQ held + a step held + KNOB 2**: that step's velocity (1 to 127).
6. **FX** and **SAVE** held: the keys still play, as before.

## Sequencer: 3. Recording

1. A pad (POLY): REC, hold a note, play another on top, let the second go, then the first later. On playback the first note goes on to where you let it go.
2. A chord built note by note (hold A, then B, then C), all let go together: each note starts on its step, they end together.
3. A bass in VOICE **LEGATO**, GLIDE 0: REC, play a line where each note is pressed before the previous one is let go. On playback the notes follow each other with no new attack. Played detached, each note starts again.
4. With a DAW sending MIDI clock (GLO > SYSTEM > SYNC = USB) at 140: the BPM shows 140 and stays there.

## Sequencer: 4. Nothing broken

PLAY / STOP, the arpeggiator, SEL held (key and chords), the sound pages, user presets, the web editor's Sequencer tab.
