# Cannoli 5R Mini: built-in lists (draft for review)

Read-only banks stored in the firmware, shown after the user's banks in the bank picker (blue). Every channel is receive only, DTMF decoding is off, and the note (10 characters at most, so it stays 2x) takes the tone row. US only: Weatheradio Canada was reportedly discontinued on 2026-03-16, so there is no REGION setting for now.

Status: draft, 2026-12-29. Frequencies marked **verify** come from memory and search results; check them against the FCC marine chart before release.

## WEATHER (NOAA, FM, wide)

| Name | MHz | Note |
| --- | --- | --- |
| WX 1 | 162.550 | NOAA WX |
| WX 2 | 162.400 | NOAA WX |
| WX 3 | 162.475 | NOAA WX |
| WX 4 | 162.425 | NOAA WX |
| WX 5 | 162.450 | NOAA WX |
| WX 6 | 162.500 | NOAA WX |
| WX 7 | 162.525 | NOAA WX |

## MARINE (US VHF, FM, wide; duplex channels tuned to the shore station's side)

Names show as `CH 16` (3x). NAVCEN now writes the US "A" channels as four digits (01A = 1001); the radio keeps the familiar names. Channels 24-26 and 84-86 lose their public-correspondence use on 2030-01-01 (NAVCEN). CH 16 and CH 13's notes are yellow.

| Name | MHz (heard) | Note | Check |
| --- | --- | --- | --- |
| CH 01A | 156.050 | PORT OPS | confirmed |
| CH 03A | 156.150 | GOVERNMENT | verify |
| CH 05A | 156.250 | PORT OPS | verify |
| CH 06 | 156.300 | SAFETY | verify |
| CH 07A | 156.350 | COMMERCIAL | verify |
| CH 08 | 156.400 | COMMERCIAL | verify |
| CH 09 | 156.450 | CALLING | confirmed |
| CH 10 | 156.500 | COMMERCIAL | verify |
| CH 11 | 156.550 | COMMERCIAL | verify |
| CH 12 | 156.600 | PORT OPS | verify |
| CH 13 | 156.650 | BRIDGE | confirmed |
| CH 14 | 156.700 | PORT OPS | verify |
| CH 15 | 156.750 | ENVIRO | verify |
| CH 16 | 156.800 | DISTRESS | confirmed |
| CH 17 | 156.850 | STATE | verify |
| CH 18A | 156.900 | COMMERCIAL | verify |
| CH 19A | 156.950 | COMMERCIAL | verify |
| CH 20 | 161.600 | PORT OPS | verify |
| CH 20A | 157.000 | PORT OPS | verify |
| CH 21A | 157.050 | USCG ONLY | verify |
| CH 22A | 157.100 | USCG | confirmed |
| CH 23A | 157.150 | USCG ONLY | verify |
| CH 24 | 161.800 | MARINE OP | verify |
| CH 25 | 161.850 | MARINE OP | verify |
| CH 26 | 161.900 | MARINE OP | verify |
| CH 27 | 161.950 | MARINE OP | verify |
| CH 28 | 162.000 | MARINE OP | verify |
| CH 63A | 156.175 | PORT OPS | verify |
| CH 65A | 156.275 | PORT OPS | verify |
| CH 66A | 156.325 | PORT OPS | verify |
| CH 67 | 156.375 | COMMERCIAL | verify |
| CH 68 | 156.425 | BOATERS | verify |
| CH 69 | 156.475 | BOATERS | verify |
| CH 70 | 156.525 | DSC DATA | confirmed |
| CH 71 | 156.575 | BOATERS | verify |
| CH 72 | 156.625 | SHIP-SHIP | verify |
| CH 73 | 156.675 | PORT OPS | verify |
| CH 74 | 156.725 | PORT OPS | verify |
| CH 77 | 156.875 | PORT OPS | verify |
| CH 78A | 156.925 | BOATERS | verify |
| CH 79A | 156.975 | COMMERCIAL | verify |
| CH 80A | 157.025 | COMMERCIAL | verify |
| CH 81A | 157.075 | GOVERNMENT | verify |
| CH 82A | 157.125 | GOVERNMENT | verify |
| CH 83A | 157.175 | USCG | verify |
| CH 84 | 161.825 | MARINE OP | verify |
| CH 85 | 161.875 | MARINE OP | verify |
| CH 86 | 161.925 | MARINE OP | verify |
| CH 87A | 157.375 | COMMERCIAL | verify |
| CH 88A | 157.425 | SHIP-SHIP | verify |
| AIS 1 | 161.975 | AIS DATA | verify |
| AIS 2 | 162.025 | AIS DATA | verify |

## RAILROAD (FM, narrow)

Source: RadioReference, Railroads (United States), last updated 2026-12-24 (Sal's PDF, kept in `backups/radioreference-railroads-us-20261229.pdf`). Names show as `CH 020` (6 characters, 3x; Sal, 2026-12-29). Railroad crews say the old numbers ("channel 20"); the radio shows the three-digit AAR number.

### Voice: AAR channels 001-097 (97 channels)

001-006 are irregular (Canada and some US trucking operations); 007-097 are 160.215 MHz + 15 kHz per channel (checked against every row of the table). Note `RAILROAD`.

| Name | MHz | | Name | MHz | | Name | MHz |
| --- | --- | --- | --- | --- | --- | --- | --- |
| CH 001 | 159.570 | | CH 002 | 159.810 | | CH 003 | 159.930 |
| CH 004 | 160.050 | | CH 005 | 160.185 | | CH 006 | 160.200 |
| CH 007 | 160.215 | | CH 008 | 160.230 | | CH 009 | 160.245 |
| CH 010 | 160.260 | | CH 011 | 160.275 | | CH 012 | 160.290 |
| CH 013 | 160.305 | | CH 014 | 160.320 | | CH 015 | 160.335 |
| CH 016 | 160.350 | | CH 017 | 160.365 | | CH 018 | 160.380 |
| CH 019 | 160.395 | | CH 020 | 160.410 | | CH 021 | 160.425 |
| CH 022 | 160.440 | | CH 023 | 160.455 | | CH 024 | 160.470 |
| CH 025 | 160.485 | | CH 026 | 160.500 | | CH 027 | 160.515 |
| CH 028 | 160.530 | | CH 029 | 160.545 | | CH 030 | 160.560 |
| CH 031 | 160.575 | | CH 032 | 160.590 | | CH 033 | 160.605 |
| CH 034 | 160.620 | | CH 035 | 160.635 | | CH 036 | 160.650 |
| CH 037 | 160.665 | | CH 038 | 160.680 | | CH 039 | 160.695 |
| CH 040 | 160.710 | | CH 041 | 160.725 | | CH 042 | 160.740 |
| CH 043 | 160.755 | | CH 044 | 160.770 | | CH 045 | 160.785 |
| CH 046 | 160.800 | | CH 047 | 160.815 | | CH 048 | 160.830 |
| CH 049 | 160.845 | | CH 050 | 160.860 | | CH 051 | 160.875 |
| CH 052 | 160.890 | | CH 053 | 160.905 | | CH 054 | 160.920 |
| CH 055 | 160.935 | | CH 056 | 160.950 | | CH 057 | 160.965 |
| CH 058 | 160.980 | | CH 059 | 160.995 | | CH 060 | 161.010 |
| CH 061 | 161.025 | | CH 062 | 161.040 | | CH 063 | 161.055 |
| CH 064 | 161.070 | | CH 065 | 161.085 | | CH 066 | 161.100 |
| CH 067 | 161.115 | | CH 068 | 161.130 | | CH 069 | 161.145 |
| CH 070 | 161.160 | | CH 071 | 161.175 | | CH 072 | 161.190 |
| CH 073 | 161.205 | | CH 074 | 161.220 | | CH 075 | 161.235 |
| CH 076 | 161.250 | | CH 077 | 161.265 | | CH 078 | 161.280 |
| CH 079 | 161.295 | | CH 080 | 161.310 | | CH 081 | 161.325 |
| CH 082 | 161.340 | | CH 083 | 161.355 | | CH 084 | 161.370 |
| CH 085 | 161.385 | | CH 086 | 161.400 | | CH 087 | 161.415 |
| CH 088 | 161.430 | | CH 089 | 161.445 | | CH 090 | 161.460 |
| CH 091 | 161.475 | | CH 092 | 161.490 | | CH 093 | 161.505 |
| CH 094 | 161.520 | | CH 095 | 161.535 | | CH 096 | 161.550 |
| CH 097 | 161.565 | |  |  | |  |  |

### Train telemetry (data bursts: a train is near)

| Name | MHz | Note |
| --- | --- | --- |
| HOT | 452.9375 | HEAD TRAIN |
| EOT | 457.9375 | END TRAIN |
| DPU 1 | 452.925 | DIST POWER |
| DPU 2 | 452.950 | DIST POWER |
| DPU 3 | 457.925 | DIST POWER |
| DPU 4 | 457.950 | DIST POWER |

### Left out

- **AAR 107-196 splinter channels:** dropped (Sal, 2026-12-29): rarely used, and a strong neighbour sounds like one of them.
- **AAR 307-488, NXDN digital:** the same frequencies as 001-196, digital voice the BK4819 cannot decode (README: not possible on this hardware). Listening there gives a buzz.
- **Data only:** ATCS (896-937 and 928 MHz), PTC (220-221 MHz, 38 channels), ITC (14), Amtrak ACSES (15), BNSF HLCS 44.580, remote-control locomotive data (452.93125-452.96875). All data bursts, no voice; about 75 more channels. Can be added as a RAIL DATA list if wanted.

## AIR (AM)

| Name | MHz | Note |
| --- | --- | --- |
| GUARD | 121.500 | EMERGENCY |
| AIR2AIR | 122.750 | AIR TO AIR |
| UNICOM | 122.800 | NO TOWER |
| MULTICOM | 122.900 | NO TOWER |
| HELO | 123.025 | HELICOPTER |
| FINGERS | 123.450 | PILOT CHAT |

GUARD's note is yellow.

## Behaviour

- In the bank picker after the user's banks, in blue; not in the A/B tap cycle.
- UP/DOWN steps through the list; the bank line shows the list's name.
- Receive only: no power letter (AM channels show `AM`), PTT refused.
- DTMF decoding off; live tone detect still works.
- No channel number on the status bar or the middle row.
- Scanning a built-in list: phase 2.

## Sources

- [U.S. VHF Channel Information (USCG NAVCEN)](https://navcen.uscg.gov/us-vhf-channel-information)
- [FCC marine VHF channel chart (PDF)](https://wireless.fcc.gov/marine/vhfchanl.pdf)
- [Railroads (United States), RadioReference](https://www.radioreference.com/db/aid/7747) (PDF from Sal, updated 2026-12-24)
- [North American railroad frequencies (ATSF)](http://atsfirc.qstation.org/North_American_railroad_frequencies.html)
- [North American Railroad Radio Frequencies (WHRC)](https://whrc-wi.org/railfreqs.htm)
- [Weatheradio Canada (Wikipedia)](https://en.wikipedia.org/wiki/Weatheradio_Canada)
