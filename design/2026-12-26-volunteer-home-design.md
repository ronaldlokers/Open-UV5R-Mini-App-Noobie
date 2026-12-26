# Noobie, a volunteer home app for the UV-5R Mini: design

> Changed 2026-12-26: no signal bars or loudness graph. Receiving and sending show as the screen colour and a label. Mockups and plan still show the meters.

The app is called `NOOBIE` on the radio. Approved on 2026-12-26.

A home app for [Open-UV5R-Mini](https://github.com/MegaTheLEGEND/Open-UV5R-Mini) on a radio used for volunteering. Whoever holds it should read the channel and see whether they are sending or receiving at a glance, and should not be able to change anything by accident.

Mockups: `directions.html` (style A, Hi-vis, is the chosen one) and `a-details.html`, both next to this file. They are the visual reference.

## Goals

- Channel name very large, in the app's own anti-aliased capitals.
- Unmistakable states when locked: yellow idle, green receiving, red sending.
- Signal strength while receiving.
- Loudness graph while sending, and while receiving if the radio can provide it.
- PIN lock that disables every key except PTT. The volume knob and power keep working.

## Not goals

- A second channel, or PTT-A and PTT-B on different channels (needs a firmware change).
- Firmware changes or a soldering mod.
- A lock that survives someone who knows the radio: holding EXIT at power-on still opens the normal screen.

## Behaviour

| State | Keys | Screen |
|---|---|---|
| Locked (normal) | PTT sends (both buttons, shown channel). MENU opens PIN entry. All others ignored. | Hi-vis |
| PIN entry | Digits; EXIT goes back | 4 places; three wrong PINs mean a 60 s wait |
| Unlocked | UP/DOWN changes channel, MENU opens the owner menu, PTT sends | White with black bars |
| Owner menu | CHANNEL, NIGHT MODE, CHANGE PIN, RADIO MENU, LOCK | |

- First start asks for a new PIN, typed twice.
- Without a key press for one minute, PIN entry, unlocked screen and menu lock again.
- Night mode is a manual on/off: coloured letters on black, same colour meanings. The app has no clock.
- Channel, PIN and night mode survive power off.
- Coming back from the radio's own menu lands locked.
- Names with a space split over two lines. Long single words are drawn narrower.

## Constraints

- One app in C for firmware system 1.0.26 or newer, built and installed with the project's web page. 16 KB of code (48 KB in external flash), 1,536 bytes of variables, no loop over about 20 ms.
- 128×128 screen; filled rectangles and text only, so the app carries its own letter bitmaps.
- Both projects are MIT with Commons Clause and a credit condition: credit and link them, do not sell.

## Approaches

1. **App only** (chosen): runs on the released firmware. No separate channel per PTT button.
2. **App plus firmware patch:** would give PTT-A and PTT-B their own channels, but means flashing and maintaining a custom build. Dropped when one channel was chosen.
3. **Rewrite the firmware's main screen:** the largest fork to maintain, for nothing the app cannot do.

## How it is built

- Start from `lockee/lockee.c` in [UV-5R-Mini-Apps](https://github.com/MegaTheLEGEND/UV-5R-Mini-Apps): home app, PIN, lock and storage already work there.
- Signal: `RADIO_Rssi()`. State: `RADIO_State()`. Sending loudness: BK4819 `REG_64`.
- Receive loudness is unproven. A small test app that shows `REG_64` (and other level registers) on the radio comes first. If nothing usable shows up, the receive screen has signal strength only.

## Left to the builder

Letter shapes and storage format, graph speed and scaling, exact pixel positions where the mockups do not work on the real screen.

## Testing

On the radio, since only the owner has one: each state, the lock ignoring every key, PIN wait, power cycle, and readability outdoors and at night.
