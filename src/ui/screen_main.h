/* Open-UV5R-Mini: the main screen. Both sides, A and B, are shown at once, each in its own panel.
 *
 *   y 0-10    status bar: F, dual watch, scan, lamp, warning, battery (ui/status.h)
 *   y 13-60   side A: badge, channel label, receive/transmit icon and S-meter; the frequency; mode tags, squelch at the right
 *   y 64-111  side B: the same
 *   y 116-127 bottom line: DTMF heard and notifications (TX refused, saved, tone match); blank otherwise
 *
 * With `single` set only the active side is shown, in the middle of the screen, with more room between its rows.
 * Cannoli: the single view is now Cannoli's large layout (screen_main.c, "Cannoli single view"), except while
 * scanning, which keeps upstream's single scan panel. Dual view is unchanged.
 *
 * A side with nothing on it now shows how long ago it was last heard where its receive icon and S-meter would be.
 *
 * The app fills a UiMain_t with what should be on screen and calls UI_MainDraw; only what changed is drawn again
 * (the LCD is slow). Nothing here reads the radio: the screen can be drawn on the PC (tests/ui_preview.py). */
#ifndef UI_SCREEN_MAIN_H
#define UI_SCREEN_MAIN_H

#include <stdbool.h>
#include <stdint.h>

enum { UI_STATE_IDLE = 0, UI_STATE_RX = 1, UI_STATE_TX = 2 };
enum { UI_TONE_NONE = 0, UI_TONE_CTCSS = 1, UI_TONE_DCS = 2 };

#define UI_METER_BARS 7
#define UI_MIC_SEGS   12   /* segments of the microphone meter on the bottom line while transmitting */

/* Cannoli: NAME SCROLL as a carousel (Sal, 2026-12-30): a long name loops round, always moving left, with
 * UI_NAME_GAP spaces between its end and its start again; name_pos counts 0 .. length + UI_NAME_GAP - 1.
 * 0 = the first version (slides to the end, pauses, jumps back to the start). */
#ifndef CANNOLI_NAME_CAROUSEL
#define CANNOLI_NAME_CAROUSEL 1
#endif
#define UI_NAME_GAP   3

/* Cannoli: NAME BROWSE (Sal, 2026-12-30): while channels are changing (name_browse), or with NAME SCROLL off, a
 * name over 7 characters shows whole at 2x: one line in the name row up to 10 characters, two lines (the bank row
 * and the name row, split at a space) for 11-12. 0 = the name row only, cut at 10. */
#ifndef CANNOLI_NAME_BROWSE
#define CANNOLI_NAME_BROWSE 1
#endif

typedef struct {
	uint32_t freq;          /* receive frequency, 10 Hz units */
	char     big[13];       /* shown instead of the frequency when set (channel name or number): large up to 9
	                         * characters, longer on two smaller lines */
	char     label[13];     /* small text by the badge: channel name or "CH-012"; "" shows "VFO" */
	char     tone[14];      /* tone text ("88.5", "D023N", "88.5/D023N"); "" when none */
	uint8_t  tone_kind;     /* UI_TONE_* */
	int8_t   shift;         /* repeater shift: -1, 0, +1 */
	uint8_t  am;                         /* 0 FM, 1 AM, 2 USB */
	bool     narrow, high_power;
	bool     rx_only;       /* a channel (or VFO) with no transmit: a crossed-out "TX" icon left of the big line */
	uint8_t  squelch;       /* this side's own, 0..9: the "SQ3" tag */
	bool     wfm;           /* broadcast FM on the MCU's FM receiver: one "WFM" tag instead of FM/AM and W/N */
	char     mode[9];       /* an app's mode (MODULATION): its name instead of FM/AM; "" = none */
	uint8_t  state;         /* UI_STATE_IDLE, UI_STATE_RX, UI_STATE_TX */
	char     since[5];      /* how long ago something was heard there: "42S", "5M", "2H"; "" = not since power-on */
	bool     since_new;     /* less than a minute */
	int8_t   meter;         /* 0..UI_METER_BARS bars lit; -1 = this side isn't tuned now, no meter */
	/* Cannoli: what the single view (docs/mockups/screen-guide-v2.pdf, pages 1-4) needs as well */
	char     bank[13];      /* the bank (zone) the channel is shown in; "" = none */
	char     name[13];      /* the channel's own name; "" = none (the single view then shows "CH 012") */
	bool     name_scroll;   /* Cannoli: NAME SCROLL on: a name over 7 characters stays 3x and shows from name_pos */
	uint8_t  name_pos;      /* Cannoli: its first character shown (the app moves it); 0 = from the start */
	bool     name_browse;   /* Cannoli: NAME BROWSE: channels are changing, show the whole name small (no 3x, no scroll) */
	uint16_t ch;            /* channel number, 1-based; 0 = VFO */
	uint32_t offset;        /* repeater offset, 10 Hz units (0 with no shift) */
	uint8_t  tone_mode;     /* UI_TMODE_*: which kind of tone, for the single view's labels */
	char     tone_tx[8];    /* the tone sent ("151.4", "D023N"), "" none */
	char     tone_rx[8];    /* the tone required on receive, "" none */
	/* Cannoli: receive bars in the single view (Sal, 2026-12-28: no RX timer; strength, peak and quality instead) */
	uint8_t  sig;           /* 0..100: the signal from -130 to -40 dBm, as WEATHER's bar (UI_SigLevel) */
	uint8_t  sig_peak;      /* the strongest sig of this transmission; 0 = none */
	uint8_t  quality;       /* 1..100: how clean the signal is (RADIO_Quality); 0 = not shown */
	uint8_t  noise_dbg;     /* calibration builds: 1 + the chip's raw noise, shown where QUAL is written; 0 = the label */
	char     heard[8];      /* Cannoli: the tone being received ("100.0", "D023N"); "" = none known (test) */
	bool     heard_match;   /* it is the channel's own receive tone: shown green, else yellow */
	char     note[11];      /* Cannoli: a built-in channel's note for the tone row ("DISTRESS", "NOAA WX"); "" = the tone */
	uint16_t note_color;    /* its colour (COLOR_TEXT, or COLOR_WARN for an emergency channel) */
	bool     builtin;       /* Cannoli: a channel of a built-in list: no channel number shown */
} UiSide_t;

/* Cannoli: the signal while receiving (Sal, 2026-12-29: a setting, the SIG bar or a needle gauge) */
enum { UI_SIG_BAR = 0, UI_SIG_NEEDLE = 1, UI_SIG_OFF = 2 /* Cannoli: no meter, the frequency 3x */ };
/* Cannoli: what the bottom row shows (DISPLAY, Sal 2026-12-30); a built-in channel's note and notices still come there */
enum { UI_BOTTOM_TONE = 0, UI_BOTTOM_CH = 1, UI_BOTTOM_OFF = 2 };

/* Cannoli: a raw RSSI (dBm = raw / 2 - 160) as sig's 0..100, -130 to -40 dBm as WEATHER's bar */
static inline uint8_t UI_SigLevel(uint16_t raw)
{
	int d = (int)raw / 2 - 160 + 130;
	return (uint8_t)(d <= 0 ? 0 : d >= 90 ? 100 : d * 100 / 90);
}

/* Cannoli: the tone row says which kind of tone, in CHIRP's and Yaesu's words (docs/CANNOLI-KEYS-MENUS.md) */
enum {
	UI_TMODE_OFF = 0,       /* TONE OFF */
	UI_TMODE_TONE,          /* TONE 151.4: a CTCSS tone sent only (repeater access) */
	UI_TMODE_TSQ,           /* TSQ 100.0: the same CTCSS tone sent and required */
	UI_TMODE_DCS,           /* DCS 023N: a DCS code sent (and, if set, the same one required) */
	UI_TMODE_SPLIT          /* TX 100.0 / RX D023N: different (or one-sided receive) tones, two rows */
};

typedef struct {
	UiSide_t side[2];       /* 0 = A, 1 = B */
	uint8_t  active;        /* the side keys act on */
	bool     single;        /* WATCH MODE SINGLE VFO: only the active side is drawn, with more room */
	char     entry[10];     /* typed digits, shown large on the active side; "" when not typing */
	uint8_t  fkey;          /* UI_F_ (ui/status.h) */
	bool     dual_watch, scan, scan_hold, lamp, strobe, warning, locked;
	uint8_t  sig_style;     /* Cannoli: the single view's signal: UI_SIG_BAR, UI_SIG_NEEDLE or UI_SIG_OFF */
	uint8_t  bottom_mode;   /* Cannoli: UI_BOTTOM_TONE, UI_BOTTOM_CH or UI_BOTTOM_OFF */
	int8_t   battery;       /* 0..4 bars, -1 unknown */
	bool     battery_low, battery_hide;
	uint16_t timer;         /* as in UiStatus_t */
	char     battery_text[6];   /* "84%" or "4.1V" shown instead of the battery icon; "" = the icon */
	uint8_t  mic;           /* microphone meter while transmitting: 0 = none, else 1 + the segments lit (0..UI_MIC_SEGS) */
	char     bottom[22];
	uint16_t bottom_color;
	uint16_t scan_pos, scan_total;
} UiMain_t;

/* Draw what differs from the last call; full = everything (after another screen was shown). */
void UI_MainDraw(const UiMain_t *v, bool full);

/* "145.52000" from 10 Hz units (9 characters, a leading space below 100 MHz). */
char *UI_FormatFreq(char *buf, uint32_t freq);

#endif
