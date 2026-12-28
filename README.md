# Cannoli 5R Mini

*Small, sweet, and packed with good stuff.*

Custom firmware for the Baofeng UV-5R Mini, built around the features I want as a ham. Scouts borrow these radios now and then, but they're my radios first.

Sal Mancuso, W6SAL

## Status

Early days. There is no Cannoli code yet.

What works so far (2026-12-18): the build-and-flash pipeline is proven on my test radio ("Guinea Pig") using [Open UV-5R Mini](https://github.com/MegaTheLEGEND/Open-UV5R-Mini) 1.0.26. On an NRFB V0.05 radio it boots, keeps its calibration and channels, receives, and still enters the cable update mode.

## The radio

| Item | Value |
| --- | --- |
| Radio | Baofeng UV-5R Mini |
| Variant | 5RMINI NRFB ("N-B" sticker in the battery bay) |
| Stock firmware | V0.05 |
| Hardware | V1.7 |
| Processor | JieLi AC695N (pi32v2 core) |
| Radio chip | Beken BK4819 |

Not sure which one you have? On stock firmware, MENU > Radio Info shows the firmware and hardware versions. Hold `8` while switching on and the screen shows `5RMINI NRF` or `5RMINI NRFB` for about a second.

## Read this before you flash anything

- Flashing can leave a radio unusable. You do it at your own risk.
- Only flash V0.05 NRFB files onto a V0.05 NRFB radio. A V0.05 radio sent the V0.04 file erases its firmware and won't start.
- Your radio's calibration lives only in the radio. No stock file has it, and CHIRP doesn't save it. A full backup means opening the case (see Open UV-5R Mini's [DUMP.md](https://github.com/MegaTheLEGEND/Open-UV5R-Mini/blob/main/docs/DUMP.md)).
- Transmit only where you're licensed or authorized.

## What's planned

**Display:** single channel view by default, an info panel for tone detect and channel notes, and a battery meter with real voltage, percentage and time left.

**Channels and banks:** FT5DR-style named banks (one channel in many banks), a Finds bank, trip profiles pushed from my phone, programming over Bluetooth or cable, and automatic repeater shift.

**Receive and scanning:** receive as wide as the chip allows, a waterfall screen, SSB receive on 2m and 70cm, Smart Search that fills a bank with active frequencies, NOAA SAME alerts in plain text, and smart priority watch.

**Built-in listening:** read-only WEATHER, MARINE, RAILROAD (AAR channels plus end-of-train and head-of-train) and AIR lists that use none of your 999 memory channels, chosen for the US or Canada, plus a weather radio screen and FM broadcast radio with station names.

**Transmit and modes:** an owner-editable TX authorization table (ships with 144-148 and 420-450 MHz), CW send and decode, automatic CW ID, DTMF macros, 1750 Hz burst, APRS and Winlink through a Bluetooth KISS TNC.

**Fox hunting and safety:** fox beacon and hunter modes, ARTS with a Find Me mode, and a one-press emergency mode.

## Not possible on this hardware

Cannoli targets the radio exactly as it comes out of the box. Every feature has to work on an unopened, unmodified UV-5R Mini, so anything that needs a hardware change is off the list.

| Feature | Why not |
| --- | --- |
| SWR meter | No forward/reflected power sensing in the radio |
| SSB transmit | The chip transmits FM only, and the amplifier isn't linear |
| DMR, C4FM, D-STAR | Proprietary AMBE voice codec, and the chip isn't built for those modulations |
| Local P25 trunking | 700 MHz sits in the chip's 630-840 MHz receive blind spot |
| HF receive | Needs an added receiver module |
| AM broadcast (530-1710 kHz) | Far below what the radio chip tunes (it starts around 18 MHz), and the FM broadcast receiver is FM only |
| Shortwave broadcast | Almost all of it is below 18 MHz, out of the radio chip's reach (same reason as HF receive) |
| GPS | Not in the radio (a phone can supply location over Bluetooth) |
| M17 digital voice | Receive needs a solder mod so the processor can hear the radio chip's audio |
| Other decoding of received audio (for example P25 Phase 1 or NXDN voice, streaming received audio to a phone) | Same solder mod |

**A note on hardware mods:** some of these could be unlocked by opening the radio and modifying it. Open UV-5R Mini documents one such mod ([RX-WIRE.md](https://github.com/MegaTheLEGEND/Open-UV5R-Mini/blob/main/docs/RX-WIRE.md)). That's not the intention of this project. Cannoli is for hams who want a better radio without picking up a soldering iron.

## Built on

Cannoli 5R Mini builds on **Open UV-5R Mini** by MegaTheLEGEND and the Open UV-5R Mini contributors: https://github.com/MegaTheLEGEND/Open-UV5R-Mini. Thank you for the groundwork, and for figuring out this radio in the first place.

Thanks also to the UV-K5 firmware community for years of BK4819 know-how.

## License

MIT with the Commons Clause and a credit condition. In plain words: you can use, copy, change and share this firmware. You can't sell it. If you share it or something made from it, credit Cannoli 5R Mini and link back to this repo. Code from other projects keeps its own license. This summary isn't the license; [LICENSE](LICENSE) is.

---

Note to self: everything gets tested on Guinea Pig first, no exceptions.

73, Sal W6SAL
