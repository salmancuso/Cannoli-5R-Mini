# Cannoli 5R Mini: keys and menus (proposal)

Draft 2, 2026-12-23. Sal accepted all seven decisions (D1 to D7) as proposed. Nothing here is built yet.

Each item is tagged **KEEP** (upstream behavior stays), **CHANGE** (upstream behavior moves or changes), or **NEW** (Cannoli adds it). Decisions Sal needs to make are numbered **D1, D2...** and collected at the end.

## Design rules

1. **Keep upstream muscle memory where it doesn't fight the spec.** Frequency entry, the F key (`#`), text entry, the key help page, menu item numbers, and the power-on combos stay as they are. Anyone coming from Open UV-5R Mini or the UV-K5 firmwares should feel at home.
2. **Never move the safety combos.** PTT-A + `=` at power-on (cable update mode) and `=` at power-on (hidden menu) stay exactly where they are. Changing them could strand a radio.
3. **Single view first.** Most controls assume one channel on screen. Dual view still works, with upstream's A/B behavior.
4. **Stock hardware only.** Every key and screen below uses parts the radio already has.
5. **Defaults suit any ham.** Cannoli ships to other operators, so nothing defaults to W6SAL. Features that need a call sign (CW ID, beacons, ARTS) stay off until one is entered.

## What upstream already gives us

Worth knowing before reading the rest, because it saves real work:

- **Zones are already FT5DR-style banks.** Upstream's zones are named groups of channels, a channel can be in several, up to 24 of them, 12-character names, stored in the same MMZ1 table Codeplug Studio writes. Cannoli renames zones to **banks** and builds on them. The table format even reserves a scan-set block (MMZS) that upstream doesn't read yet: that's our "scan a chosen set of banks".
- **Single view exists.** WATCH MODE = SINGLE VFO already draws one side. Cannoli makes it the default and adds the info panel and the both-PTTs rule.
- **Waterfall and spectrum apps exist** in upstream's apps repo, not built in. Cannoli builds its own waterfall screen with cursor, tune and save.
- **The side key `=` is already programmable** (press, double press, hold), and `=` held while transmitting already sends the 1750 Hz burst.

## Main screen keys

### The keypad

| Key | Press | Hold (about 0.5 s) | Tag |
| --- | --- | --- | --- |
| `UP` / `DOWN` | next / previous channel **in the current bank** (VFO: step) | button-map action | CHANGE (bank-aware) |
| `MENU` | open the menu | button-map action | KEEP |
| `EXIT` | cancel / back | | KEEP |
| `V/M` | VFO or channel mode | button-map action | KEEP |
| `A/B` | **single view: next bank**; dual view: switch side (upstream) | **bank picker list** | CHANGE (D1) |
| `*` | wide / narrow | key lock | KEEP |
| `#` | F key on/off | scan (the current bank set) | KEEP, scan becomes bank-aware |
| Flashlight | lamp off / on / strobe | key help page | KEEP (see D2 for emergency) |
| `0`-`9` | frequency or channel entry | shortcuts below | CHANGE (shortcut list) |
| PTT-A / PTT-B | **single view: both transmit on the one channel**; dual view: A and B | | CHANGE (spec) |

### Side key `=`

| Gesture | Default | Tag |
| --- | --- | --- |
| Press | monitor on/off (latched) | CHANGE (upstream default: hold only) |
| Double press | **priority watch on/off** | NEW (D3) |
| Hold | monitor while held | KEEP |
| Hold while transmitting | 1750 Hz burst | KEEP |

All three stay remappable in BUTTON MAP, as upstream does.

### Held digits (main screen shortcuts)

Upstream has three shortcuts that duplicate other keys (hold `3` = V/M, hold `9` = monitor, hold `2` = A/B swap). Cannoli frees those for its own screens.

| Hold | Upstream | Cannoli | Tag |
| --- | --- | --- | --- |
| `1` | next step size | next step size | KEEP |
| `2` | swap side A and B | **single / dual view** | CHANGE |
| `3` | VFO / channel mode (same as V/M) | **Smart Search** | CHANGE |
| `4` | signal meter | **fox hunter** (the signal meter, grown up) | CHANGE |
| `5` | spectrum | **waterfall** | CHANGE |
| `6` | transmit power | transmit power | KEEP |
| `7` | VOX (F then `7`) | VOX (F then `7`) | KEEP |
| `8` | watch mode | **NOAA alert history** | CHANGE (D4) |
| `9` | monitor (same as `=`) | **weather** (NOAA channels) | CHANGE |
| `0` | FM broadcast radio | FM broadcast radio | KEEP |
| `*` | key lock | key lock | KEEP |
| `#` | scan | scan | KEEP |

F-key combos stay as upstream has them (F + UP/DOWN squelch, F + A/B reverse, F + V/M channel to VFO, F + `*` tone scan). New ones:

| Combo | Does | Tag |
| --- | --- | --- |
| F then `0` | save the current frequency to the **Finds** bank | NEW |
| F then `1` | DTMF macro list | NEW |
| F then `2` | send CW ID now | NEW |

### While scanning

KEEP upstream (`0` skips, `1` clears skips, UP/DOWN change direction, EXIT stops and returns), plus: **`3` locks out the channel** for good (per-channel lockout, spec "scan polish"). NEW.

### Emergency (spec: "one long press")

Proposal: **hold the flashlight key for 3 seconds.** At 0.5 s the key help page appears as it does today; keep holding and the screen counts down `EMERGENCY 3... 2... 1...` with beeps. Let go before zero and nothing is sent. At zero: alarm tone plus CW ID on the emergency channel set in the menu. Any key stops it. (D2)

## Main screen layout (single view)

| Area | Shows | Tag |
| --- | --- | --- |
| Top bar | volume, squelch, scan, lamp, Bluetooth, F, padlock, battery | KEEP, plus icons for priority watch, dead-man armed, NOAA alert waiting | 
| Bank line | the current bank's name, e.g. `TROOP 2233` | NEW |
| Channel | name large, frequency under it, tags (FM, W/N, power, shift, CTC/DCS) | KEEP |
| Info panel | tone detected on the incoming signal (`HEARD CTC 100.0`), then the channel note | NEW |
| Bottom line | RX/TX timers, DTMF, CW read live, PTT refusal reasons | KEEP |

Battery: SYSTEM > BATTERY gains **TIME LEFT** next to ICON, PERCENT and VOLTS (spec smarter battery meter). CHANGE.

## Splash screen (NEW, Sal's idea, 2026-12-23)

At power-on: a cannoli picture with the words **CANNOLI RADIO OS**, and one line underneath that the owner picks.

| DISPLAY > SPLASH LINE | Shows |
| --- | --- |
| CALL SIGN | the owner's call sign (from TRANSMIT > CALL SIGN; falls back to BATTERY until one is entered) |
| BATTERY | volts and percent |
| NONE | nothing |

What upstream gives us: a 128 x 128 power-on picture in the external flash (0x0C0000, 32 KB), shown for 1.5 s at power-on, uploadable from the web tools (`src/app/app.c` `splash()`). Two ways to get the cannoli there:

- **A: the firmware draws it** from a few simple shapes plus the text. Small, always there, no upload needed. Owners can still upload their own picture to replace it.
- **B: ship a cannoli picture** that the phone/computer app writes into the picture area; the firmware only adds the text line on top.

Proposal: A, so every Cannoli radio shows it out of the box; an uploaded picture still wins if present. The artwork is our own drawing. Open: should the splash say CANNOLI RADIO OS while ABOUT says CANNOLI 5R MINI, or one name everywhere?

## Readability (requirement, Sal, 2026-12-23)

Goal: **every screen readable at arm's length without reading glasses.** On Guinea Pig, upstream's single view still uses small text and leaves much of the screen empty.

Directions to explore before finalizing any screen:

- Single view uses the room it has: channel name and frequency drawn large (2x or more), fewer small tags.
- A high-contrast theme option (bright text on black, no dim grays for anything important).
- A larger, bolder font for menus (upstream already supports uploadable fonts, e.g. `assets/fonts/ui-plus-9x12`).
- Mock up each screen on the computer first with upstream's preview tool (`python tests/ui_preview.py` draws the firmware's own screens on a PC), so looks can be judged without flashing.

## Screen guide decisions (Sal, 2026-12-28)

From `docs/mockups/screen-guide-v1.pdf`:

| Topic | Decision |
| --- | --- |
| Long channel names (more than 7 characters at the big size) | New setting DISPLAY > NAME SCROLL: OFF, SLOW, MEDIUM, FAST. OFF shows the first 7 characters (proposal; full name still in the channel menu). |
| Priority banner | Accepted: banner on screen, MENU jumps to the priority channel, EXIT clears it |
| Find Me, starting a buddy's beacon | Hold PTT for **5 seconds** (was 3) |
| Find Me, "I'M OK" on your own radio | Hold `=` for **3 seconds** (proposal for "a few seconds") to say you're OK and stop the beacon. The screen says how: `I'M OK: HOLD = 3 SEC`, with a countdown while held, so nobody has to guess. |
| Splash screen | Mockup approved (`docs/mockups/splash-screen.png`): cannoli, CANNOLI, RADIO OS, bottom line per SPLASH LINE |
| Banks | 24 named banks (upstream MMZ1 table, Codeplug Studio compatible); FINDS uses one; ALL is virtual |

## Built-in listening (Sal, 2026-12-28)

Screens: `docs/mockups/screen-guide-v2.pdf`, pages 19 to 23.

| Feature | Decision |
| --- | --- |
| Weather radio | A readable weather screen (hold `9`): channel, large frequency, signal meter, alert status. No live view or waterfall of the other weather channels: one receiver. MENU finds the strongest channel (audio pauses while it looks). |
| Built-in lists | Read-only banks WEATHER, MARINE, RAILROAD, AIR, stored in the firmware, not in the 999 user memories. Shown in blue after the user's banks in the bank picker. |
| Region | New SYSTEM > REGION: US or CANADA, picks which built-in lists apply (not the TX table). |
| Railroad | All AAR road channels plus EOT (457.9375) and HOT (452.9375) telemetry channels; exact list to research. EOT decoding (brake pressure, motion, unit ID) is a research item: it would rely on the BK4819's built-in FSK modem, as APRS receive does. Not proven. |
| Aircraft | AIR list in AM: 121.500 emergency, 122.750 air-to-air, 123.450 "Fingers" air-to-air chat, 122.800 / 122.900 UNICOM and MULTICOM, 123.025 helicopter. Local airport channels from the phone; Smart Search in AM on 118-137 MHz. Receive only. |
| FM broadcast | Yes: upstream's FM receiver (64-108 MHz, RDS). Cannoli screen (hold `0`): large frequency, RDS name, stereo, presets. |
| AM broadcast, shortwave | Not possible on this hardware (README table). |
| Bank picker | At 2x a row fits about 10 characters, so the highlighted bank's channel count shows in the top bar, not on every row. |

## Main screen details (Sal, 2026-12-28)

Preview of the real drawing code: `docs/mockups/main-screen-preview.png`. Proposed changes: `docs/mockups/tone-and-notes-mock.png`.

| Topic | Decision / proposal |
| --- | --- |
| Notes | A channel's note fills both panel rows (up to about 20 characters at 2x, left aligned, wrapped at a space) and replaces the TONE / CH rows. Built-in lists carry their own notes: MARINE CH 16 shows `DISTRESS &` / `CALLING`. Source for marine names and uses: USCG NAVCEN US VHF channel table (navcen.uscg.gov/us-vhf-channel-information), shortened to fit. |
| Built-in names | Marine channels named `CH 16` (fits 3x); no tone rows on marine (receive only, no tones). Mock of the other lists: `docs/mockups/built-in-lists-mock.png`. |
| WEATHER entries | `WX 1` to `WX 7` by the standard NOAA numbering (WX 1 = 162.550, WX 2 = 162.400, ...); note `NOAA WX` / alert status (`NO ALERTS` in green, or the alert). Canada's three channels when REGION = CANADA. |
| RAILROAD entries | `EOT` 457.9375 (note `END OF` / `TRAIN`), `HOT` 452.9375 (`HEAD OF` / `TRAIN`), AAR road channels named by number (`AAR 07` ... `AAR 97`) with no note, since each railroad assigns them differently; local railroad names can come from the phone. Narrow (N), receive only. |
| AIR entries | `GUARD` 121.500 (`EMERGENCY` / `ONLY`, in yellow), `FINGERS` 123.450 (`AIR-TO-AIR` / `CHAT`), `UNICOM` 122.800 (`NO-TOWER` / `AIRPORTS`), `AIR2AIR` 122.750 (`PILOT TO` / `PILOT`), `HELO` 123.025 (`HELICOPTER` / `AIR-TO-AIR`), plus MULTICOM 122.900. AM, receive only. |
| Service banks on screen | No power tag (receive only), RX tag in red, the note in place of tone rows. |
| Tone row (proposal) | Says which kind of tone, in the words CHIRP and Yaesu use: `TONE 151.4` (sent only, repeater access), `TSQ 100.0` (tone squelch, sent and required), `DCS 031N`, `TONE OFF`. Different tones each way: `TX 100.0` on row 1 and `RX D023N` on row 2. |

## Menu tree

Upstream's sections: CHANNEL, SCAN, TRANSMIT, APPS, BLUETOOTH, SYSTEM, ABOUT. Cannoli keeps the item-number scheme (numbers run on across sections, type a number to jump).

| Section | Contents | Tag |
| --- | --- | --- |
| **CHANNEL** | upstream items, plus NOTE (the channel note), SHIFT gains AUTO (band plan, manual override) | CHANGE |
| **BANKS** | CURRENT BANK, SCAN SET (pick banks), FINDS (open the Finds bank), TRIP (name of the profile last pushed from the phone, read-only) | NEW |
| **SCAN** | upstream items (WATCH MODE moves to DISPLAY), RESUME (STOP, TIME, CARRIER), PRIORITY (channel or short list), PEEK EVERY, QSO WINDOW, RETURN AFTER | CHANGE |
| **TRANSMIT** | upstream items, TX TABLE (read-only list of allowed ranges; edited from phone or computer), CALL SIGN, CW ID (OFF, 10 MIN, custom), DTMF MACROS (read-only list; edited from phone) | CHANGE |
| **ALERTS** | NOAA SAME (ON/OFF), COUNTIES (from the phone or typed codes), HISTORY, ALERT JUMPS (always on for NOAA, per spec) | NEW |
| **MODES** | CW (speed, tone, keyer), APRS TNC (on/off, Bluetooth KISS), WINLINK (same TNC) | NEW |
| **FIND & SAFETY** | FOX BEACON (interval, sound, power steps, counter), FOX HUNT settings, ARTS (on/off, find-me, locate code, dead-man timer and its warning), EMERGENCY CHANNEL | NEW |
| **DISPLAY** | VIEW (SINGLE, DUAL), WATCH MODE (from SCAN), INFO PANEL (tone, note, both), NAME SCROLL (OFF, SLOW, MEDIUM, FAST), SPLASH LINE (CALL SIGN, BATTERY, NONE), SHOW A AS / SHOW B AS, BATTERY, BACKLIGHT, BRIGHTNESS | NEW (gathers upstream items) |
| **APPS** | upstream | KEEP |
| **BLUETOOTH** | upstream | KEEP |
| **SYSTEM** | upstream items not moved above | KEEP |
| **ABOUT** | name **Cannoli 5R Mini**, version, build; `1` system info; `*` ROM rescue | CHANGE (name) |

### The hidden menu (power on with `=` held)

Upstream: REGION, TX LOCK, PC INSTALL. REGION and TX LOCK carry preset services (GMRS, PMR446, UHF CB). The spec says **no service presets; the TX table stays owner-editable.** Proposal: replace REGION and TX LOCK with a single **TX TABLE** item that shows the table and lets the owner turn ranges on or off (adding and editing ranges stays on the phone/computer app). PC INSTALL stays. (D5)

## Decisions for Sal

| # | Question | Decision (accepted 2026-12-23) |
| --- | --- | --- |
| D1 | In single view, should `A/B` press switch banks? (It has no job there today.) | Yes; hold for the bank picker |
| D2 | Emergency trigger: flashlight held 3 s, or something else? | Flashlight 3 s with a countdown you can cancel |
| D3 | Priority watch on/off: `=` double press? | Yes |
| D4 | Hold `8`: NOAA alert history, or keep upstream's watch mode? | Alert history; watch mode moves to the DISPLAY menu |
| D5 | Drop upstream's REGION/TX LOCK presets in favor of the owner TX table? | Yes, per spec |
| D6 | Rename upstream "zones" to "banks" everywhere (menus, CPS)? | Yes |
| D7 | Default view for a fresh radio: single? | Yes, per spec |

## Not in this draft

The phone/computer app screens, the waterfall and Smart Search screen layouts, and the fox hunter screen. Each gets its own short proposal once the keys are settled.

---

Sal, mark this up however you like; I'll keep the next draft honest to whatever you change.
