# Bluetooth

Bluetooth LE MIDI, the FM-1 as the device a computer or phone connects to. Off by default. On a real FM-1 since 2026-12-22 (a
Mac: connecting, notes to the FM-1 and the editor's messages both ways; a phone and hours of use not yet). That was without pairing: the
encrypted link that is now needed has not been on a real FM-1.

Two things only a real FM-1 showed, now tested in `tests/bt_test.c`: the interrupts are attached in `bt_boot`, before
`fm1_guard_lock_top` write-protects their table, and let go at the end of `bt_start` (held, the FM-1 is seen but never
answers).

- `firmware/src/ble/`, `hal/fm1_ble*.h`, `hal/fm1_rf_cal.h`: the Bluetooth stack and the radio driver, without JieLi's
  libraries. From [Optimist](https://github.com/w0ts/optimist) through Melodee and ChoralRoot; only the part Tugboat
  needs (no scanning, no connecting out, no Bluetooth audio). The files' comments name documents of those projects.
- `firmware/src/bt.c`: Tugboat's side. Both directions join USB's paths in `usb.c`, so notes, clock and the editor's
  [protocol](editor-protocol.md) are the same on both.

## Rules

- **Off touches nothing**: no radio, no change of the supplies.
- **The radio starts only at power-on**, last, before the interrupts come on (about 0.1 s). Started later it froze units. So ON in
  the menu restarts the FM-1 by itself: 1.5 s after the knob rests and once nothing plays, the sound and the loop saved first. It comes
  back on the same page, with PAIR open if no device is known. It never restarts twice for one turn of the knob.
- **After a failed start** (a crash or hang in the first 30 s) the next one leaves the radio off.
- **No update and no UBOOT over Bluetooth**: those commands are dropped there. A cut link in an update could leave the
  FM-1 dark.
- **One editor at a time**: an answer goes to the side that asked. A new command from one side ends a half-sent one from
  the other.
- **New devices only in the menu's minute.** PAIR in the menu lets devices pair for 60 seconds, or until one is connected. Without
  pairing there are no notes and no editor: the MIDI port needs an encrypted link. A device that has paired comes back at any time.
- **What this does not do.** The pairing is LE legacy, Just Works: somebody
  listening with the right tools during that minute can get the key. The FM-1's name can be seen by all while it is on, and a stranger
  can hold the link for up to 10 s before it is ended. The FM-1 keeps one secret and makes every device's key from it, so it has no list
  of devices: one alone cannot be forgotten, FACTORY RESET forgets all. A device paired before this rule is still known.
- The switch, the FM-1's Bluetooth address and the pairing are kept with the settings, and are never in a backup.

## Cost

About 33 KB of the program, 4 KB of RAM and 3 KB of the sound buffers' memory. `FELUCCA_BT=0 ./build.sh` leaves it out.

## Delay

Measured on one FM-1 with a Mac, 2026-12-22 (`tugboat-flasher`, `ble/latency.swift` and `ble/outgoing.py`), against USB:

- **The FM-1's notes to the Mac**: 5.7 ms later, 1 ms of spread.
- **The Mac's notes to the FM-1**: 12.4 ms later, over 7.5 ms: a Mac sends once every 7.5 ms, the shortest Bluetooth has.

From a note over USB to its sound in the USB audio input: 6.6 ms, 0.9 ms of spread (7.9 and 1.7 before the sound's blocks
went from 256 to 128 samples; the headphone output gains another 2.9 ms by calculation).

## Tests

`tests/bt_test.c` (Tugboat's side, through real Bluetooth MIDI packets, and the minute), `tests/ble_stack_test.c` test_gate (a stranger,
two pairings, both back after a power-off), `tests/ble_*_test.c` (the stack, on a model of the
radio), `tests/editor_repro.c` 8 (the settings). On an FM-1: [hardware-tests.md](hardware-tests.md).
