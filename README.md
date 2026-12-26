# Noobie

A home screen for the Baofeng UV-5R Mini running [Open-UV5R-Mini](https://github.com/MegaTheLEGEND/Open-UV5R-Mini), made for a radio handed to a volunteer: one channel in large letters, a screen that turns green while receiving and red while sending, and a PIN that leaves nothing but PTT.

Needs system 1.0.26 or newer. The design and mockups are in [`design/`](design/).

## Install

1. Connect the radio with the programming cable and open [Sources](https://megathelegend.github.io/Open-UV5R-Mini/remote.html#radio/sources) on the web page.
2. Paste `https://github.com/ronaldlokers/Open-UV5R-Mini-App-Noobie`, add it, and install `NOOBIE`. `PROBE` in the same list is the level test below.
3. On the radio, set `NOOBIE` as the home app.

The first start asks for a 4-digit PIN, typed twice.

## Keys

| State | Keys |
|---|---|
| Locked (normal) | PTT sends on the channel shown. MENU asks for the PIN. Nothing else does anything. |
| Unlocked | UP / DOWN change channel (empty memories are skipped). MENU opens the settings. PTT sends. |
| Settings | UP / DOWN choose, MENU changes, EXIT goes back. Channel, night mode, change PIN, the radio's own menu, lock. |

The volume knob and power always work. After one minute without a key the radio locks itself. Three wrong PINs mean a one minute wait, also after power off and on. Coming back from the radio's menu it is locked. Channel, PIN and night mode survive power off; a change is stored within a few seconds. After a wrong PIN the next try can take up to 5 seconds ("SAVING"). If the radio refuses to send (busy channel, flat battery, time-out), the screen says NOT SENDING.

## Limits

- The lock guards against fingers. **EXIT held at power-on starts the normal screen**, and the radio can still be programmed over the cable.
- While PTT is held, the firmware still sends keypad tones (digits, `*`, `#`) and 1750 Hz; an app cannot stop that.
- One channel: both PTT buttons use it.
- No loudness graph while receiving until `RX_LEVEL_REG` in `src/noobie.c` is set; see below.
- Forgot the PIN: hold EXIT while switching on. The radio starts in safe mode, which neither sends nor receives. Set the home app back to normal, delete `NOOBIE` (the radio deletes its data with it), switch off and on, and install it again.

## Tuning the loudness graph

`probe/probe.c` is a small app that shows the level registers of the radio chip. Install it, listen to a silent channel, then to someone speaking, then speak while sending, and note which register follows the voice and over what range. Set `RX_LEVEL_REG`, `LEVEL_FLOOR` and `LEVEL_CEIL` in `src/noobie.c` accordingly.

## Building

`make test` runs the tests on a computer. `make app APP=src` builds the app with the firmware's own toolchain and prints its size.

## Credits

- [Open-UV5R-Mini](https://github.com/MegaTheLEGEND/Open-UV5R-Mini) by MegaTheLEGEND and contributors: the firmware and the build tools.
- [UV-5R-Mini-Apps](https://github.com/MegaTheLEGEND/UV-5R-Mini-Apps), LOCKEE by @michalsiman: the model for the lock and the home app.

MIT with Commons Clause, see [LICENSE.md](LICENSE.md): credit and link the projects, do not sell.
