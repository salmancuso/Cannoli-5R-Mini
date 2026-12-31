/* Open-UV5R-Mini: the main screen (layout in ui/screen_main.h). */
#include "ui/screen_main.h"
#include "driver/st7735s.h"
#include "ui/helper.h"
#include "ui/icons.h"
#include "ui/status.h"
#include "ui/theme.h"
#include "ui/userfont.h"

#define BAR_H     11u
#define PANEL_Y0  13u
#define PANEL_H   48u
#define PANEL_GAP 3u
#define BOTTOM_Y  116u
/* one side only: where its rows are, from SINGLE_Y */
#define SINGLE_Y    20u
#define SINGLE_BIG  26u
#define SINGLE_TAGS 52u

static UiMain_t s_shown;

/* the firmware has no C library: memcpy and memset only (driver/mem.c) */
static int differ(const char *a, const char *b)
{
	while (*a && *a == *b)
		a++, b++;
	return *a != *b;
}

char *UI_FormatFreq(char *b, uint32_t f)
{
	uint32_t mhz = f / 100000u, rest = f % 100000u;
	char *p = b;

	if (mhz >= 1000)                     /* "1296.5000": still 9 characters */
		*p++ = (char)('0' + mhz / 1000);
	*p++ = mhz >= 100 ? (char)('0' + mhz / 100 % 10) : ' ';
	*p++ = (char)('0' + mhz / 10 % 10);
	*p++ = (char)('0' + mhz % 10);
	*p++ = '.';
	for (uint32_t d = 10000u; d > (mhz >= 1000 ? 1u : 0u); d /= 10)
		*p++ = (char)('0' + rest / d % 10);
	*p = 0;
	return b;
}

/* ------------------------------------------------------------------------------------------- status bar */
/* A tag: text in a filled pill, 9 pixels high, the corners rounded off; the value goes inside with its label
 * ("CT 88.5"), so a tag reads as one thing (Sean, 2026-11-24: values outside the bubbles looked odd). Returns the x
 * after it and a 3-pixel gap. */
static uint8_t pill_on(uint8_t x, uint8_t y, const char *text, uint16_t fill, uint16_t around)
{
	uint8_t n = 0, w;

	while (text[n])
		n++;
	w = (uint8_t)(6 * n + 3);
	if (x + w > LCD_WIDTH)
		return x;
	ST7735S_FillRect(x, y, w, 9, fill);
	UI_PrintString(text, (uint8_t)(x + 2), (uint8_t)(y + 1), COLOR_BG, fill, 1);
	ST7735S_FillRect(x, y, 1, 1, around);
	ST7735S_FillRect((uint8_t)(x + w - 1), y, 1, 1, around);
	ST7735S_FillRect(x, (uint8_t)(y + 8), 1, 1, around);
	ST7735S_FillRect((uint8_t)(x + w - 1), (uint8_t)(y + 8), 1, 1, around);
	return (uint8_t)(x + w + 3);
}

static uint8_t pill(uint8_t x, uint8_t y, const char *text, uint16_t fill)
{
	return pill_on(x, y, text, fill, COLOR_BG);
}

static void flag_icon(const Icon_t *icon, uint8_t x, bool on, uint16_t color)
{
	if (on)
		UI_DrawIcon(icon, x, 1, color, COLOR_BAR);
	else
		ST7735S_FillRect(x, 1, icon->w, icon->h, COLOR_BAR);
}

static void draw_battery(const UiMain_t *v)
{
	UiStatus_t s = { .battery = v->battery, .battery_low = v->battery_low, .battery_hide = v->battery_hide,
	                 .timer = v->timer };

	for (unsigned i = 0; i < sizeof s.battery_text; i++)
		s.battery_text[i] = v->battery_text[i];
	UI_DrawBattery(&s);                  /* the same as on every other screen (ui/status.c) */
}

static void draw_status(const UiMain_t *v, bool full)
{
	const UiMain_t *o = &s_shown;

	if (full) {
		ST7735S_FillRect(0, 0, LCD_WIDTH, BAR_H, COLOR_BAR);
	}
	/* F at the far left, as on every screen (ui/status.h) */
	if (full || v->fkey != o->fkey)
		UI_DrawFKey(v->fkey);
	/* no volume: the radio has a knob; squelch is each side's, in its tags. Dual watch as a tag */
	if (full || v->dual_watch != o->dual_watch) {
		if (v->dual_watch)
			pill_on(12, 1, "DW", COLOR_INFO, COLOR_BAR);
		else
			ST7735S_FillRect(12, 1, 15, 9, COLOR_BAR);
	}
	/* the icons sit left of x 102 so a battery percentage ("100%", from x 103) has room */
	if (full || v->scan != o->scan || v->scan_hold != o->scan_hold)
		flag_icon(&ICON_STATUS_SCAN, 58, v->scan, v->scan_hold ? COLOR_RX : COLOR_WARN);
	if (full || v->lamp != o->lamp || v->strobe != o->strobe)
		flag_icon(&ICON_STATUS_LAMP, 69, v->lamp, v->strobe ? COLOR_TX : COLOR_WARN);
	if (full || v->warning != o->warning)
		flag_icon(&ICON_STATUS_WARNING, 80, v->warning, COLOR_TX);
	if (full || v->locked != o->locked)
		flag_icon(&ICON_STATUS_LOCK, 92, v->locked, COLOR_WARN);
	if (full || v->battery != o->battery || v->battery_low != o->battery_low || v->battery_hide != o->battery_hide
	    || v->timer != o->timer || differ(v->battery_text, o->battery_text))
		draw_battery(v);
}

/* ------------------------------------------------------------------------------------------- side panels */
static uint8_t panel_y(uint8_t side) { return (uint8_t)(PANEL_Y0 + side * (PANEL_H + PANEL_GAP)); }

static void draw_meter(uint8_t y, int8_t lit, uint8_t state)
{
	if (lit < 0) {
		ST7735S_FillRect(104, y, 22, 9, COLOR_BG);
		return;
	}
	for (int i = 0; i < UI_METER_BARS; i++) {
		uint8_t h = (uint8_t)(3 + i), x = (uint8_t)(105 + 3 * i);
		uint16_t c = i < lit ? (state == UI_STATE_TX ? COLOR_TX : COLOR_RX) : COLOR_FAINT;
		if (h < 9)
			ST7735S_FillRect(x, y, 2, (uint8_t)(9 - h), COLOR_BG);
		ST7735S_FillRect(x, (uint8_t)(y + 9 - h), 2, h, c);
	}
}



/* the time since the last reception goes where the icon and the meter are, while there is nothing to show there */
static bool ago(const UiSide_t *s) { return s->since[0] && s->state == UI_STATE_IDLE && s->meter <= 0; }

static void draw_ago(const UiSide_t *s, uint8_t y)
{
	char b[7] = "      ";
	unsigned n = 0;

	while (s->since[n])
		n++;
	for (unsigned i = 0; i < n; i++)
		b[6u - n + i] = s->since[i];
	UI_PrintString(b, 91, y, s->since_new ? COLOR_RX : COLOR_DIM, COLOR_BG, 1);
}

static uint16_t freq_color(const UiSide_t *s, bool active)
{
	if (s->state == UI_STATE_TX)
		return COLOR_TX;
	if (s->state == UI_STATE_RX)
		return COLOR_RX;
	return active ? COLOR_TEXT : COLOR_DIM;
}

static unsigned length(const char *s)
{
	unsigned n = 0;

	while (s[n])
		n++;
	return n;
}

static void draw_tags(const UiSide_t *s, uint8_t y, bool active)
{
	uint16_t c = active ? COLOR_INFO : COLOR_DIM;
	const char *mode = s->wfm ? "WFM" : s->mode[0] ? s->mode : s->am > 1 ? "USB" : s->am ? "AM" : "FM";
	char tone[18], sq[4] = "SQ0", *p = tone;
	uint8_t x = 2, gap = 3, sq_x = LCD_WIDTH - 21;
	unsigned w;

	/* "CT 88.5"; a DCS code already says what it is ("D023N"), and so does a split "88.5/D023N" */
	if (s->tone_kind != UI_TONE_NONE) {
		const char *q = s->tone;
		bool split = false;
		for (const char *r = q; *r; r++)
			split |= *r == '/';
		if (s->tone_kind == UI_TONE_CTCSS && !split) {
			*p++ = 'C'; *p++ = 'T'; *p++ = ' ';
		}
		while (*q && p < tone + sizeof tone - 1)
			*p++ = *q++;
	}
	*p = 0;
	sq[2] = (char)('0' + s->squelch % 10u);
	/* the squelch stays at the right. A long pair of tones leaves less room: the tags move together, and the squelch
	 * is only its digit */
	w = 2u + 6u * length(mode) + 6u;
	if (!s->wfm)
		w += 24u;
	if (s->shift)
		w += 12u;
	if (tone[0])
		w += 6u * length(tone) + 6u;
	if (!s->wfm && w > sq_x) {
		gap = 1;
		sq_x = LCD_WIDTH - 9;
	}

	ST7735S_FillRect(0, y, LCD_WIDTH, 9, COLOR_BG);
	x = (uint8_t)(pill(x, y, mode, c) - 3 + gap);
	if (!s->wfm) {                       /* WFM is receive only: no power letter, and no squelch */
		x = (uint8_t)(pill(x, y, s->narrow ? "N" : "W", c) - 3 + gap);
		x = (uint8_t)(pill(x, y, s->high_power ? "H" : "L", active && s->high_power ? COLOR_WARN : c) - 3 + gap);   /* power as a letter */
	}
	if (s->shift)
		x = (uint8_t)(pill(x, y, s->shift > 0 ? "+" : "-", c) - 3 + gap);
	if (tone[0])
		pill(x, y, tone, c);
	if (!s->wfm)
		pill(sq_x, y, sq_x == LCD_WIDTH - 9 ? sq + 2 : sq, active ? COLOR_TEXT : COLOR_DIM);
}

/* A receive-only channel: a pixel "TX" crossed out in red, left of the big name or frequency. Two 1-bit icons of one
 * size (assets/icons/notx_*.txt), drawn as one so that each has its own colour. The big line then starts at NOTX_X,
 * which still holds its 9 characters. */
#define NOTX_X 15u

static void draw_no_tx(uint8_t y)
{
	const Icon_t *t = &ICON_NOTX_TEXT, *x = &ICON_NOTX_CROSS;
	uint8_t stride = (uint8_t)((t->w + 7u) / 8u);

	ST7735S_SetWindow(1, y, t->w, t->h);
	for (uint8_t row = 0; row < t->h; row++)
		for (uint8_t col = 0; col < t->w; col++) {
			unsigned i = row * stride + col / 8u, bit = 7u - col % 8u;
			ST7735S_PushPixel(x->bits[i] >> bit & 1u ? COLOR_TX : t->bits[i] >> bit & 1u ? COLOR_TEXT : COLOR_BG);
		}
	ST7735S_End();
}

/* Stable scanning heading, the selected display content, and real list progress.
 * Compact text fits the full channel name. Only the active panel changes; RX/hold uses draw_side. */
static bool scan_panel(const UiMain_t *v, uint8_t n)
{
	return v->active == n && v->scan && !v->scan_hold && v->side[n].state == UI_STATE_IDLE && !v->entry[0];
}

static void scan_text(const char *text, uint8_t x, uint8_t y, uint16_t color)
{
	UI_PrintString(text, x, y, color, COLOR_BG, 1);

}

static void draw_scan(const UiMain_t *v, uint8_t n, bool full)
{
	const UiSide_t *s = &v->side[n], *o = &s_shown.side[n];
	uint8_t y = v->single ? SINGLE_Y : panel_y(n);
	uint8_t detail = v->single ? 43u : 23u, progress = v->single ? 72u : 39u;
	char b[12], count[8];
	if (full) {
		UI_DrawIcon(n ? &ICON_SIDE_B : &ICON_SIDE_A, 2, (uint8_t)(y + 1), COLOR_ACCENT, COLOR_BG);
		if (!v->single)
			ST7735S_FillRect(0, (uint8_t)(y + PANEL_H - 1), LCD_WIDTH, 1, COLOR_ACCENT);
		UI_PrintString("SCANNING", 10, (uint8_t)(y + (v->single ? 23u : 12u)), COLOR_TEXT, COLOR_BG, v->single ? 2 : 1);

	}
	if (full || differ(s->label, o->label))
		UI_PrintPadded(s->label, 14, (uint8_t)(y + 2), COLOR_TEXT, COLOR_BG, 12);
	if (full || s->freq != o->freq || differ(s->big, o->big)) {
		ST7735S_FillRect(0, (uint8_t)(y + detail), LCD_WIDTH, 16, COLOR_BG);
		scan_text(s->big[0] ? s->big : UI_FormatFreq(b, s->freq), 10, (uint8_t)(y + detail), COLOR_TEXT);
	}
	if (full || v->scan_pos != s_shown.scan_pos || v->scan_total != s_shown.scan_total) {
		ST7735S_FillRect(0, (uint8_t)(y + progress), LCD_WIDTH, 8, COLOR_BG);
		if (v->scan_total) {
			const char *p = UI_FormatDec(b, v->scan_pos, v->scan_pos >= 100 ? 3 : v->scan_pos >= 10 ? 2 : 1);
			unsigned at = 0;
			while (*p && at < 3) count[at++] = *p++;
			count[at++] = '/';
			p = UI_FormatDec(b, v->scan_total, v->scan_total >= 100 ? 3 : v->scan_total >= 10 ? 2 : 1);
			while (*p && at < sizeof count - 1) count[at++] = *p++;
			count[at] = 0;
			scan_text(count, (uint8_t)(126u - at * 6u), (uint8_t)(y + progress), COLOR_INFO);
			unsigned lit = (unsigned)v->scan_pos * 20u / v->scan_total;
			for (unsigned i = 0; i < 20; i++)
				ST7735S_FillRect((uint8_t)(10 + i * 3), (uint8_t)(y + progress + 3), 2, 3,
				                 i < lit ? COLOR_ACCENT : COLOR_FAINT);
		}
	}
}

static void draw_side(const UiMain_t *v, uint8_t n, bool full)
{
	const UiSide_t *s = &v->side[n], *o = &s_shown.side[n];
	bool active = v->active == n, was = s_shown.active == n;
	bool typing = active && v->entry[0], typed = was && s_shown.entry[0];
	uint8_t y = v->single ? SINGLE_Y : panel_y(n);
	uint8_t big = v->single ? SINGLE_BIG : 14u, tags = v->single ? SINGLE_TAGS : 35u;
	char b[12];

	bool scanning = scan_panel(v, n), scanned = scan_panel(&s_shown, n);
	if (scanning != scanned) {
		ST7735S_FillRect(0, y, LCD_WIDTH, v->single ? PANEL_Y0 + 2 * PANEL_H + PANEL_GAP - 1 - y : PANEL_H, COLOR_BG);
		full = true;
	}
	if (scanning) {
		draw_scan(v, n, full);
		return;
	}

	if (full || active != was) {
		UI_DrawIcon(n ? &ICON_SIDE_B : &ICON_SIDE_A, 2, (uint8_t)(y + 1), active ? COLOR_ACCENT : COLOR_DIM, COLOR_BG);
		if (!v->single)
			ST7735S_FillRect(0, (uint8_t)(y + PANEL_H - 1), LCD_WIDTH, 1, active ? COLOR_ACCENT : COLOR_BAR);
	}
	if (full || active != was || differ(s->label, o->label))
		UI_PrintPadded(s->label[0] ? s->label : "VFO", 14, (uint8_t)(y + 2), active ? COLOR_TEXT : COLOR_DIM, COLOR_BG, 12);
	bool a = ago(s), changed = full || a != ago(o);
	if (changed)
		ST7735S_FillRect(91, (uint8_t)(y + 1), 37, 9, COLOR_BG);
	if (a && (changed || differ(s->since, o->since) || s->since_new != o->since_new))
		draw_ago(s, (uint8_t)(y + 2));
	if (!a && (changed || s->state != o->state)) {
		if (s->state == UI_STATE_IDLE)
			ST7735S_FillRect(92, (uint8_t)(y + 1), 9, 9, COLOR_BG);
		else
			UI_DrawIcon(s->state == UI_STATE_TX ? &ICON_STATE_TX : &ICON_STATE_RX, 92, (uint8_t)(y + 1),
			            s->state == UI_STATE_TX ? COLOR_TX : COLOR_RX, COLOR_BG);
	}
	if (!a && (changed || s->meter != o->meter || s->state != o->state))
		draw_meter((uint8_t)(y + 1), s->meter, s->state);
	if (typing) {
		if (!full && !typed && o->rx_only)
			ST7735S_FillRect(0, (uint8_t)(y + big), LCD_WIDTH, 14, COLOR_BG);
		if (full || !typed || differ(v->entry, s_shown.entry))
			UI_PrintString(v->entry, 10, (uint8_t)(y + big), COLOR_WARN, COLOR_BG, 2);
	} else if (full || typed || active != was || s->freq != o->freq || differ(s->big, o->big) || s->state != o->state
	           || s->rx_only != o->rx_only) {
		uint8_t bx = s->rx_only ? NOTX_X : 10u;
		const char *t = s->big[0] ? s->big : UI_FormatFreq(b, s->freq);
		if (!full)                           /* the lowest row of a name that was on two lines */
			ST7735S_FillRect(0, (uint8_t)(y + big + 14), LCD_WIDTH, 1, COLOR_BG);
		if (!full && s->rx_only != o->rx_only)   /* the big line starts somewhere else: all of it cleared */
			ST7735S_FillRect(0, (uint8_t)(y + big), LCD_WIDTH, 14, COLOR_BG);
		if (s->rx_only)
			draw_no_tx((uint8_t)(y + big + 1));   /* the middle of the 14-pixel line */
		unsigned len = length(t);
		if (!full && s->big[0] && UFONT_Ready() && len * UFONT_Width() > LCD_WIDTH - bx - 2u)
			ST7735S_FillRect(bx, (uint8_t)(y + big), (uint8_t)(LCD_WIDTH - bx), 14, COLOR_BG);   /* a wide font name before */
		if (s->big[0] && UFONT_Ready() && len * UFONT_Width() <= LCD_WIDTH - bx - 2u) {
			/* a channel's name in its installed font: the whole 14-pixel line from bx, so a longer name from
			 * before leaves nothing of itself */
			ST7735S_FillRect(bx, (uint8_t)(y + big), (uint8_t)(LCD_WIDTH - bx), 14, COLOR_BG);
			UFONT_Print(t, bx, (uint8_t)(y + big + (14u - UFONT_Height()) / 2u), freq_color(s, active), COLOR_BG,
			            (uint8_t)len);
		} else if (len <= 9) {                  /* large, 9 characters */
			char p[10];
			unsigned i = 0;
			for (; i < 9 && t[i]; i++)
				p[i] = t[i];
			for (; i < 9; i++)
				p[i] = ' ';
			p[9] = 0;
			UI_PrintString(p, bx, (uint8_t)(y + big), freq_color(s, active), COLOR_BG, 2);
		} else {
			/* too long for large: two lines of small text, split at the space nearest the middle (dropped), or
			 * half way through a name with no space */
			char l1[13], l2[13];
			unsigned cut = (len + 1) / 2, skip = 0, i;
			for (unsigned d = 0; d <= len / 2; d++) {
				if (cut >= d && cut - d > 0 && t[cut - d] == ' ') { cut -= d; skip = 1; break; }
				if (cut + d < len && t[cut + d] == ' ') { cut += d; skip = 1; break; }
			}
			for (i = 0; i < cut && i < 12; i++)
				l1[i] = t[i];
			l1[i] = 0;
			for (i = 0; cut + skip + i < len && i < 12; i++)
				l2[i] = t[cut + skip + i];
			l2[i] = 0;
			ST7735S_FillRect(bx, (uint8_t)(y + big), 108, 14, COLOR_BG);
			UI_PrintString(l1, bx, (uint8_t)(y + big), freq_color(s, active), COLOR_BG, 1);
			UI_PrintString(l2, bx, (uint8_t)(y + big + 8), freq_color(s, active), COLOR_BG, 1);
		}
	}
	if (full || active != was || s->am != o->am || s->narrow != o->narrow || s->wfm != o->wfm || s->high_power != o->high_power
	    || s->squelch != o->squelch
	    || differ(s->mode, o->mode)
	    || s->shift != o->shift || s->tone_kind != o->tone_kind || differ(s->tone, o->tone))
		draw_tags(s, (uint8_t)(y + tags), active);
}

/* The microphone meter: in the empty part of the bottom line, centred between the end of the text and the right edge
 * (the text is at most 14 characters while it is on). Green, then yellow from two thirds, red from five sixths. */
#define MIC_SEGS UI_MIC_SEGS
static uint8_t mic_x(const char *text)
{
	unsigned n = 0;

	while (text[n])
		n++;
	return (uint8_t)(6u * n + (LCD_WIDTH - 6u * n - MIC_SEGS * 3u) / 2u);
}

static void draw_mic(int8_t lit, uint8_t x0)
{
	for (int i = 0; i < MIC_SEGS; i++) {
		uint16_t c = i >= lit ? COLOR_FAINT : i * 6 >= MIC_SEGS * 5 ? COLOR_TX : i * 3 >= MIC_SEGS * 2 ? COLOR_WARN : COLOR_RX;
		ST7735S_FillRect((uint8_t)(x0 + 3 * i), BOTTOM_Y + 2, 2, 7, c);
	}
}

/* ------------------------------------------------------------------------------------------- Cannoli single view */
/* Cannoli: the single view, large enough to read without glasses (docs/mockups/screen-guide-v2.pdf, pages 1-4).
 * Rows (a character cell is 6 x 8 pixels times the scale):
 *   y 0-10    status bar, as upstream; red with ON THE AIR while transmitting
 *   y 13      bank line, 2x, blue ("TROOP 2233"; "VFO" in VFO mode)
 *   y 30      the big line, 3x: the channel's name (first 7 characters), or the frequency in VFO mode, or typed digits
 *   y 55      the frequency, 2x (memory mode) and + or - for a repeater (nothing for simplex): white, green
 *             receiving, red transmitting; in VFO mode "SHIFT +" / "SHIFT -" (Cannoli, Sal 2026-12-28)
 *   y 73      tags as 2x pills (mode, N, RX ONLY, squelch); while receiving SIG and its smooth bar
 *   y 92      the middle row: CH 005 (blank in VFO mode); QUAL and its smooth bar while receiving; notices
 *   y 109     a rule, then the tone row at y 112 (TONE 151.4, TSQ 100.0, DCS 023N, TONE SPLIT)
 * Each part is drawn again only when what it shows has changed (the LCD is slow). */
#define C_BANK_Y   13u
#define C_BIG_Y    30u
#define C_FREQ_Y   55u
#define C_TAGS_Y   73u
#define C_MID_Y    92u                   /* Cannoli: the meters stacked (Sal, 2026-12-28); were two rows at 96, 112 */
#define C_RULE_Y   109u
#define C_TONE_Y   112u
#define C_INFO_Y   84u                   /* Cannoli: with the meter off, the row under the 3x frequency (CH, + H) */

static bool s_cannoli_shown;            /* the last full draw was the Cannoli single view */

static bool same_text(const char *a, const char *b) { return !differ(a, b); }

/* "146.520", or "462.5625" / "146.52125" when the finer digits are not zero; "1296.500" above 1 GHz */
static char *c_freq(char *b, uint32_t f)
{
	uint32_t mhz = f / 100000u, rest = f % 100000u;
	char *p = b;
	unsigned dec = 3;

	if (rest % 100u)
		dec = rest % 10u ? 5u : 4u;
	if (mhz >= 1000u)
		*p++ = (char)('0' + mhz / 1000u);
	if (mhz >= 100u)
		*p++ = (char)('0' + mhz / 100u % 10u);
	if (mhz >= 10u)
		*p++ = (char)('0' + mhz / 10u % 10u);
	*p++ = (char)('0' + mhz % 10u);
	*p++ = '.';
	for (uint32_t d = 10000u, i = 0; i < dec; d /= 10u, i++)
		*p++ = (char)('0' + rest / d % 10u);
	*p = 0;
	return b;
}

/* "+0.600" from an offset in 10 Hz units */
__attribute__((unused))                 /* Cannoli: the offset is no longer shown (Sal, 2026-12-28) */
static char *c_offset(char *b, int8_t shift, uint32_t off)
{
	char *p = b;
	uint32_t mhz = off / 100000u, khz = off % 100000u / 100u;

	*p++ = shift < 0 ? '-' : '+';
	if (mhz >= 10u)
		*p++ = (char)('0' + mhz / 10u % 10u);
	*p++ = (char)('0' + mhz % 10u);
	*p++ = '.';
	*p++ = (char)('0' + khz / 100u);
	*p++ = (char)('0' + khz / 10u % 10u);
	*p++ = (char)('0' + khz % 10u);
	*p = 0;
	return b;
}

/* text at scale k, cut to what fits from x */
static void c_text(const char *t, uint8_t x, uint8_t y, uint16_t fg, uint16_t bg, uint8_t k)
{
	char b[22];
	unsigned max = (LCD_WIDTH - x) / (6u * k), i = 0;

	for (; i < max && i < sizeof b - 1 && t[i]; i++)
		b[i] = t[i];
	b[i] = 0;
	UI_PrintString(b, x, y, fg, bg, k);
}

/* a 2x pill, 18 pixels high; returns the x after it plus a 3-pixel gap */
static uint8_t c_pill(uint8_t x, const char *t, uint16_t fill)
{
	uint8_t w = (uint8_t)(12u * length(t) + 3u);

	if (x + w > LCD_WIDTH)
		return x;
	ST7735S_FillRect(x, C_TAGS_Y, w, 18, fill);
	UI_PrintString(t, (uint8_t)(x + 2), (uint8_t)(C_TAGS_Y + 2), COLOR_BG, fill, 2);
	ST7735S_FillRect(x, C_TAGS_Y, 1, 1, COLOR_BG);
	ST7735S_FillRect((uint8_t)(x + w - 1), C_TAGS_Y, 1, 1, COLOR_BG);
	ST7735S_FillRect(x, (uint8_t)(C_TAGS_Y + 17), 1, 1, COLOR_BG);
	ST7735S_FillRect((uint8_t)(x + w - 1), (uint8_t)(C_TAGS_Y + 17), 1, 1, COLOR_BG);
	return (uint8_t)(x + w + 3);
}

__attribute__((unused))                 /* Cannoli: tags moved (2026-12-29) */
static void c_tags(const UiSide_t *s)
{
	const char *mode = s->wfm ? "WFM" : s->mode[0] ? s->mode : s->am > 1 ? "USB" : s->am ? "AM" : "FM";
	char sq[4] = "SQ0";
	uint8_t x = 2, sq_w = 39, sq_x = (uint8_t)(LCD_WIDTH - sq_w - 1);

	ST7735S_FillRect(0, C_TAGS_Y, LCD_WIDTH, 18, COLOR_BG);
	sq[2] = (char)('0' + s->squelch % 10u);
	/* Cannoli (Sal, 2026-12-28): plain FM is the norm, so no FM tag, and the power letter moved up after the
	 * frequency; only what is out of the ordinary is tagged here. Was: the mode always, then H or L. */
	if (s->wfm || s->mode[0] || s->am)
		x = c_pill(x, mode, COLOR_INFO);
	if (s->narrow && !s->am && !s->wfm && x + 15u <= sq_x)
		x = c_pill(x, "N", COLOR_INFO);
	if (s->rx_only && x + 27u <= sq_x)
		c_pill(x, "RX", COLOR_TX);
	if (!s->wfm)
		c_pill(sq_x, sq, COLOR_TEXT);
}

/* Cannoli: smooth bars, as WEATHER's (Sal, 2026-12-28: no chunks): 70 columns right of a 2x label. Column i takes the
 * level's colour up to the level, white for a 2-column peak mark held above it, faint after. Only the runs of columns
 * whose colour changed are drawn again, and nothing is cleared first, so a bar never flickers. */
#define C_BAR_X 56u
#define C_BAR_W 70u

static uint16_t c_bar_col(unsigned i, uint8_t level, uint8_t peak, uint16_t lit)
{
	unsigned w = level * C_BAR_W / 100u, p = peak * C_BAR_W / 100u;

	if (i < w)
		return lit;
	if (p > w + 1u && i + 2u >= p && i < p)
		return COLOR_WARN;                   /* the peak: yellow (Sal, 2026-12-29), the S9 tick stays white */
	return COLOR_FAINT;
}

static void c_bar(uint8_t y, uint8_t level, uint8_t peak, uint16_t lit, bool fresh, uint8_t was, uint8_t was_peak,
                  uint16_t was_lit)
{
	for (unsigned i = 0; i < C_BAR_W; ) {
		uint16_t c = c_bar_col(i, level, peak, lit);
		unsigned j = i + 1u;
		if (!fresh && c == c_bar_col(i, was, was_peak, was_lit)) {
			i++;
			continue;
		}
		while (j < C_BAR_W && c_bar_col(j, level, peak, lit) == c
		       && (fresh || c != c_bar_col(j, was, was_peak, was_lit)))
			j++;
		ST7735S_FillRect((uint8_t)(C_BAR_X + i), y, (uint8_t)(j - i), 12, c);
		i = j;
	}
}

/* Cannoli: SIG and its smooth bar with the peak mark, lined up with QUAL under it */
static void c_meter(const UiSide_t *s, const UiSide_t *o, bool fresh)
{
	if (fresh) {
		ST7735S_FillRect(0, C_TAGS_Y, LCD_WIDTH, 18, COLOR_BG);
		UI_PrintString("SIG", 2, (uint8_t)(C_TAGS_Y + 1), COLOR_DIM, COLOR_BG, 2);
	}
	c_bar((uint8_t)(C_TAGS_Y + 3), s->sig, s->sig_peak, COLOR_RX, fresh, o->sig, o->sig_peak, COLOR_RX);
}

/* Cannoli: the QUAL bar on the middle row while receiving, under SIG: green when the signal is clean, yellow when
 * it is fair, red when it is noisy */
static uint16_t c_quality_color(uint8_t q)
{
	return q >= 70u ? COLOR_RX : q >= 40u ? COLOR_WARN : COLOR_TX;
}

static void c_quality(const UiSide_t *s, bool fresh, uint8_t was)
{
	uint8_t q = s->quality;

	if (s->noise_dbg) {                      /* a calibration build: the chip's raw noise in the label's place */
		char b[8] = "N   ";
		unsigned n = s->noise_dbg - 1u;
		b[1] = n >= 100u ? (char)('0' + n / 100u) : ' ';
		b[2] = n >= 10u ? (char)('0' + n / 10u % 10u) : ' ';
		b[3] = (char)('0' + n % 10u);
		if (fresh)
			ST7735S_FillRect(0, C_MID_Y, LCD_WIDTH, 16, COLOR_BG);
		UI_PrintString(b, 2, C_MID_Y, COLOR_WARN, COLOR_BG, 2);
	} else if (fresh) {
		ST7735S_FillRect(0, C_MID_Y, LCD_WIDTH, 16, COLOR_BG);
		UI_PrintString("QUAL", 2, C_MID_Y, COLOR_DIM, COLOR_BG, 2);
	}
	c_bar((uint8_t)(C_MID_Y + 3), q, 0, c_quality_color(q), fresh, was, 0, c_quality_color(was));
}

/* Cannoli: the needle gauge (Sal, 2026-12-29), in the SIG row and the middle row together (y 73-107) while receiving:
 * the S reading large at the left ("S7", or "S9" over "+20"), and at the right half an ellipse with ticks at S3, S5,
 * S7, S9, +20 and +40 (red past S9), a yellow needle and the peak as a white mark on the arc. S9 is -93 dBm (VHF) and
 * an S unit 6 dB; S2 to S9 take the left 60 % of the sweep, S9 to +50 dB the rest, as on a real meter. Only the
 * needle is drawn again as the signal moves (the old one in the background colour, then the new one and the hub). */
#define G_X0   C_TAGS_Y                  /* the gauge's area: y 73-107 */
#define G_H    35u
#define G_CX   90
#define G_CY   106
#define G_RX   35
#define G_RY   31
static const int16_t G_SIN[91] = {
	0, 18, 36, 54, 71, 89, 107, 125, 143, 160, 178, 195, 213, 230, 248, 265, 282, 299, 316, 333, 350, 367, 384, 400,
	416, 433, 449, 465, 481, 496, 512, 527, 543, 558, 573, 587, 602, 616, 630, 644, 658, 672, 685, 698, 711, 724, 737,
	749, 761, 773, 784, 796, 807, 818, 828, 839, 849, 859, 868, 878, 887, 896, 904, 912, 920, 928, 935, 943, 949, 956,
	962, 968, 974, 979, 984, 989, 994, 998, 1002, 1005, 1008, 1011, 1014, 1016, 1018, 1020, 1022, 1023, 1023, 1024,
	1024 };                              /* sin(0..90 degrees) x 1024: the firmware has no maths library */

static int g_sin(int a) { return a <= 90 ? G_SIN[a] : G_SIN[180 - a]; }   /* 0..180 */
static int g_cos(int a) { return a <= 90 ? G_SIN[90 - a] : -G_SIN[a - 90]; }

/* sig (0..100, -130 to -40 dBm) as the needle's angle: 170 degrees at the left to 10 at the right */
static int g_angle(uint8_t sig)
{
	int f = sig <= 41u ? sig * 600 / 41 : 600 + (sig - 41) * 400 / 59;   /* sig 41 = -93 dBm = S9 */
	return 170 - 160 * (f > 1000 ? 1000 : f) / 1000;
}

/* a point at angle a and k/100 of the radius */
static void g_point(int a, int k, int *x, int *y)
{
	*x = G_CX + G_RX * k * g_cos(a) / 102400;
	*y = G_CY - G_RY * k * g_sin(a) / 102400;
}

static void g_dot(int x, int y, uint16_t c)
{
	if (x >= 0 && x + 2 <= LCD_WIDTH && y >= (int)G_X0 && y + 2 <= (int)(G_X0 + G_H))
		ST7735S_FillRect((uint8_t)x, (uint8_t)y, 2, 2, c);
}

static void g_line(int a, int k0, int k1, uint16_t c)   /* radial, from k0 to k1 hundredths of the radius */
{
	int x0, y0, x1, y1, dx, dy, sx, sy, e;
	g_point(a, k0, &x0, &y0);
	g_point(a, k1, &x1, &y1);
	dx = x1 > x0 ? x1 - x0 : x0 - x1; dy = y1 > y0 ? y0 - y1 : y1 - y0;
	sx = x0 < x1 ? 1 : -1; sy = y0 < y1 ? 1 : -1; e = dx + dy;
	for (;;) {
		g_dot(x0, y0, c);
		if (x0 == x1 && y0 == y1)
			break;
		int e2 = 2 * e;
		if (e2 >= dy) { e += dy; x0 += sx; }
		if (e2 <= dx) { e += dx; y0 += sy; }
	}
}

static void g_arc(uint8_t peak)
{
	static const uint8_t TICK[] = { 1, 14, 28, 41, 63, 86 };   /* S3, S5, S7, S9, +20, +40 as sig */
	int s9 = g_angle(41);

	for (int a = 170; a >= 10; a -= 2) {
		int x, y;
		g_point(a, 100, &x, &y);
		g_dot(x, y, a < s9 ? COLOR_TX : COLOR_DIM);
	}
	for (unsigned i = 0; i < sizeof TICK; i++)
		g_line(g_angle(TICK[i]), 86, 100, TICK[i] == 41u ? COLOR_TEXT : TICK[i] > 41u ? COLOR_TX : COLOR_DIM);
	if (peak)
		g_line(g_angle(peak), 80, 100, COLOR_WARN);   /* the peak: yellow (Sal, 2026-12-29) */
}

static void g_needle(uint8_t sig, uint16_t c)
{
	g_line(g_angle(sig), 12, 76, c);
	if (c != COLOR_BG)
		ST7735S_FillRect(G_CX - 3, G_CY - 2, 7, 3, COLOR_DIM);   /* the hub */
}

/* "S7", or "S9" and "+20": the reading in S units */
static void g_reading(uint8_t sig, char s[4], char over[4])
{
	int dbm = -130 + sig * 90 / 100;

	s[0] = 'S';
	s[2] = over[0] = 0;
	if (!sig)
		s[1] = '0';                          /* nothing there: S0, with the needle at rest */
	else if (dbm < -93) {
		int n = 9 - (-93 - dbm + 5) / 6;
		s[1] = (char)('0' + (n < 1 ? 1 : n));
	} else {
		int n = (dbm + 93) / 10 * 10;
		s[1] = '9';
		if (n >= 10) {
			over[0] = '+';
			over[1] = (char)('0' + n / 10);
			over[2] = '0';
			over[3] = 0;
		}
	}
}

static void c_gauge(const UiSide_t *s, const UiSide_t *o, bool fresh)
{
	char a[4], b[4], c[4], d[4];

	g_reading(s->sig, a, b);
	g_reading(o->sig, c, d);
	if (fresh)
		ST7735S_FillRect(0, G_X0, LCD_WIDTH, G_H, COLOR_BG);
	if (fresh || differ(a, c) || differ(b, d)) {
		ST7735S_FillRect(0, G_X0, 50, G_H, COLOR_BG);
		UI_PrintString(a, 2, (uint8_t)(G_X0 + 3), COLOR_TEXT, COLOR_BG, 2);
		UI_PrintString(b, 2, (uint8_t)(G_X0 + 19), COLOR_TX, COLOR_BG, 2);
	}
	if (fresh || s->sig_peak != o->sig_peak) {
		if (!fresh && o->sig_peak)
			g_line(g_angle(o->sig_peak), 80, 100, COLOR_BG);
		g_arc(s->sig_peak);
	}
	if (fresh || g_angle(s->sig) != g_angle(o->sig)) {
		if (!fresh) {
			g_needle(o->sig, COLOR_BG);
			if (s->sig_peak)                 /* the old needle's tip may have touched the peak mark */
				g_line(g_angle(s->sig_peak), 80, 100, COLOR_WARN);
		}
		g_needle(s->sig, COLOR_WARN);
	}
}

/* one panel row: a dim label at the left and a white value at the right, or the value alone if both don't fit */
static void c_row(uint8_t y, const char *label, const char *value)
{
	unsigned lw = length(label), vw = length(value);

	ST7735S_FillRect(0, y, LCD_WIDTH, 16, COLOR_BG);
	if (lw && lw + 1u + vw <= 10u)
		UI_PrintString(label, 2, y, COLOR_DIM, COLOR_BG, 2);
	c_text(value, (uint8_t)(vw <= 10u ? 126u - 12u * vw : 2u), y, COLOR_TEXT, COLOR_BG, 2);
}

/* Cannoli: the tone heard on the tone row: "TONE 100.0" / "DCS 023N", the value green when it is the channel's own
 * receive tone, yellow when it is not (or the channel has none) */
static void c_heard(const UiSide_t *s)
{
	bool dcs = s->heard[0] == 'D';
	const char *v = dcs ? s->heard + 1 : s->heard;
	unsigned vw = length(v);

	ST7735S_FillRect(0, C_TONE_Y, LCD_WIDTH, 16, COLOR_BG);
	UI_PrintString(dcs ? "DCS" : "TONE", 2, C_TONE_Y, COLOR_DIM, COLOR_BG, 2);
	c_text(v, (uint8_t)(126u - 12u * vw), C_TONE_Y, s->heard_match ? COLOR_RX : COLOR_WARN, COLOR_BG, 2);
}

/* a notice from the app (TX refused, tone match, DTMF heard) on row y: large when it fits. The middle row, or the tone
 * row while receiving, so QUAL stays put (Cannoli, Sal 2026-12-29) */
static void c_notice(uint8_t y, const char *t, uint16_t color)
{
	unsigned n = length(t);

	ST7735S_FillRect(0, y, LCD_WIDTH, 16, COLOR_BG);
	if (n <= 10u)
		UI_PrintString(t, 2, y, color, COLOR_BG, 2);
	else
		c_text(t, 2, (uint8_t)(y + 4), color, COLOR_BG, 1);
}

static void c_copy(char *d, const char *s, unsigned n)
{
	unsigned i = 0;

	for (; i + 1 < n && s[i]; i++)
		d[i] = s[i];
	d[i] = 0;
}

/* the tone as one row, for every kind but UI_TMODE_SPLIT: returns the label, the value goes into v */
static const char *c_tone(char *v, const UiSide_t *s)
{
	switch (s->tone_mode) {
	case UI_TMODE_TONE:
		c_copy(v, s->tone_tx, 8);
		return "TONE";
	case UI_TMODE_TSQ:
		c_copy(v, s->tone_tx, 8);
		return "TSQ";
	case UI_TMODE_DCS:                   /* the label says DCS, so "D023N" loses its D */
		c_copy(v, s->tone_tx[0] == 'D' ? s->tone_tx + 1 : s->tone_tx, 8);
		return "DCS";
	default:
		c_copy(v, "OFF", 8);
		return "TONE";
	}
}

/* Cannoli (Sal, 2026-12-29): with the meter always on, the channel, the squelch and narrow go on the status bar's
 * left, small: "CH058 SQ1", "058 SQ1 N" (narrow: CH dropped to fit), "SQ1" / "SQ1 N" in VFO mode. x 12-65, left of
 * the lamp icon. */
static void c_status_build(const UiSide_t *s, char b[12])
{
	char *p = b;
	if (s->ch && !s->builtin) {              /* a built-in list's channel has no number of the user's */
		char d[6];
		const char *q = UI_FormatDec(d, s->ch, 3);
		if (!s->narrow) {
			*p++ = 'C';
			*p++ = 'H';
		}
		while (*q)
			*p++ = *q++;
		*p++ = ' ';
	}
	*p++ = 'S';
	*p++ = 'Q';
	*p++ = (char)('0' + s->squelch % 10u);
	if (s->narrow && !s->am && !s->wfm) {
		*p++ = ' ';
		*p++ = 'N';
	}
	*p = 0;
}

static void c_status_text(const UiSide_t *s, const UiSide_t *o, bool force)
{
	char a[12], b[12];

	c_status_build(s, a);
	c_status_build(o, b);
	if (force || differ(a, b)) {
		ST7735S_FillRect(12, 0, 54, BAR_H, COLOR_BAR);
		UI_PrintString(a, 12, 2, COLOR_DIM, COLOR_BAR, 1);
	}
}

#if CANNOLI_NAME_BROWSE
/* Cannoli: NAME BROWSE (Sal, 2026-12-30): the whole name on two 2x lines, the bank row and the name row: a channel
 * name of 11-12 characters while browsing, or always with NAME SCROLL off */
static bool c_two_line(const UiSide_t *s, bool typing)
{
	return !typing && s->ch != 0 && s->name[0] && (s->name_browse || !s->name_scroll) && length(s->name) > 10u;
}

/* how many characters line 1 takes, and where line 2 starts: at the last space that leaves both lines 10 or fewer,
 * else a plain cut at 10 */
static unsigned c_split(const char *t, unsigned *next)
{
	unsigned n = length(t), lo = n > 11u ? n - 11u : 1u, i = n - 1u < 10u ? n - 1u : 10u;

	for (; i >= lo && i > 0u; i--)
		if (t[i] == ' ') {
			*next = i + 1u;
			return i;
		}
	*next = 10u;
	return 10u;
}
#endif

static void draw_cannoli(const UiMain_t *v, bool full)
{
	const UiSide_t *s = &v->side[v->active], *o = &s_shown.side[s_shown.active];
	bool vfo = s->ch == 0, typing = v->entry[0] != 0, tx = s->state == UI_STATE_TX;
	char b[16], c[16];

	/* status bar: upstream's, or red with ON THE AIR while transmitting (the battery stays). Only the bar is drawn
	 * again when transmitting starts or stops, not the whole screen (Sal, 2026-12-28: a full redraw took about half a
	 * second before ON THE AIR showed). */
	bool was_tx = !full && o->state == UI_STATE_TX;
	if (tx) {
		if (full)
			ST7735S_FillRect(0, 0, LCD_WIDTH, BAR_H, COLOR_BAR);
		if (full || !was_tx) {
			ST7735S_FillRect(0, 0, 102, BAR_H, COLOR_TX);
			UI_PrintString("ON THE AIR", 3, 2, COLOR_TEXT, COLOR_TX, 1);
		}
		if (full || !was_tx || v->battery != s_shown.battery || differ(v->battery_text, s_shown.battery_text))
			draw_battery(v);
	} else if (v->scan) {                    /* Cannoli (Sal, 2026-12-29): scanning, as ON THE AIR but yellow */
		bool was_scan = !full && !was_tx && s_shown.scan;
		if (full || was_tx)
			ST7735S_FillRect(0, 0, LCD_WIDTH, BAR_H, COLOR_BAR);
		if (!was_scan) {
			ST7735S_FillRect(0, 0, 102, BAR_H, COLOR_WARN);
			UI_PrintString("SCANNING", 3, 2, COLOR_BG, COLOR_WARN, 1);
		}
		if (!was_scan || v->battery != s_shown.battery || differ(v->battery_text, s_shown.battery_text))
			draw_battery(v);
	} else
	{
		bool was_scan = !full && s_shown.scan;   /* Cannoli: back from scanning, the bar from scratch too */
		draw_status(v, full || was_tx || was_scan);   /* back from transmitting: upstream's bar from scratch */
		c_status_text(s, o, full || was_tx || was_scan);
	}

	/* bank line */
#if CANNOLI_NAME_BROWSE
	bool two = c_two_line(s, typing), was_two = !full && c_two_line(o, s_shown.entry[0] != 0);
	unsigned two_next = 0;
#else
	bool two = false, was_two = false;
#endif
	if (full || vfo != (o->ch == 0) || !same_text(s->bank, o->bank) || !same_text(s->label, o->label)
	    || two != was_two || (two && !same_text(s->name, o->name))) {   /* Cannoli: NAME BROWSE */
		ST7735S_FillRect(0, C_BANK_Y, LCD_WIDTH, 16, COLOR_BG);
#if CANNOLI_NAME_BROWSE
		if (two) {                       /* the name's first line takes the bank's place while browsing */
			char l[11];
			unsigned k = c_split(s->name, &two_next), i = 0;
			for (; i < k && i < 10u; i++)
				l[i] = s->name[i];
			l[i] = 0;
			c_text(l, 2, C_BANK_Y, COLOR_TEXT, COLOR_BG, 2);
		} else
#endif
		if (vfo)
			c_text(s->label[0] ? s->label : "VFO", 2, C_BANK_Y, COLOR_INFO, COLOR_BG, 2);
		else
			c_text(s->bank[0] ? s->bank : "MEMORY", 2, C_BANK_Y, COLOR_INFO, COLOR_BG, 2);
	}

	/* the big line: typed digits, the frequency (VFO) or the name */
	uint16_t fc = freq_color(s, true);
	if (full || typing != (s_shown.entry[0] != 0) || differ(v->entry, s_shown.entry) || vfo != (o->ch == 0)
	    || !same_text(s->name, o->name) || s->ch != o->ch || (vfo && (s->freq != o->freq || s->state != o->state))
	    || s->name_scroll != o->name_scroll || s->name_pos != o->name_pos   /* Cannoli: NAME SCROLL */
	    || s->name_browse != o->name_browse || two != was_two) {          /* Cannoli: NAME BROWSE */
		const char *t;
		uint16_t col = COLOR_TEXT;
		if (typing) {
			unsigned j = 0;
			for (; v->entry[j] && j < sizeof b - 1; j++)
				b[j] = v->entry[j];
			while (j && b[j - 1] == ' ')     /* the app pads with spaces at the end: not needed here */
				j--;
			b[j] = 0;
			t = b;
			col = COLOR_WARN;
		} else if (vfo) {
			t = c_freq(b, tx && s->shift ? (s->shift > 0 ? s->freq + s->offset : s->freq - s->offset) : s->freq);
			col = fc;
		} else if (s->name[0])
			t = s->name;
		else {
			const char *d = UI_FormatDec(c, s->ch, 3);
			char *p = b;
			*p++ = 'C'; *p++ = 'H'; *p++ = ' ';
			while (*d)
				*p++ = *d++;
			*p = 0;
			t = b;
		}
		/* Cannoli: NAME SCROLL (Sal, 2026-12-30): a channel's name over 7 characters stays 3x, 7 characters of it from
		 * name_pos (the app steps it). Seven 3x cells fill the line from x 2 with their background, so a step needs no
		 * clearing first, and the line does not flicker. */
		bool scroll = !typing && !vfo && s->name[0] && s->name_scroll && !s->name_browse && length(t) > 7u;
		bool was_scroll = !full && !(s_shown.entry[0] != 0) && o->ch != 0 && o->name[0] && o->name_scroll
		                  && !o->name_browse && length(o->name) > 7u && same_text(s->name, o->name);
		if (scroll) {
			char w[8];
			unsigned p = s->name_pos, i = 0;
#if CANNOLI_NAME_CAROUSEL
			/* Cannoli: carousel: the name, UI_NAME_GAP spaces, then the name again, round and round */
			unsigned ring = length(t) + UI_NAME_GAP;
			p %= ring;
			for (; i < 7u; i++) {
				unsigned k = (p + i) % ring;
				w[i] = k < length(t) ? t[k] : ' ';
			}
#else
			if (p > length(t) - 7u)
				p = length(t) - 7u;
			for (; i < 7u; i++)
				w[i] = t[p + i];
#endif
			w[7] = 0;
			if (!was_scroll)
				ST7735S_FillRect(0, C_BIG_Y, LCD_WIDTH, 24, COLOR_BG);
			UI_PrintString(w, 2, C_BIG_Y, col, COLOR_BG, 3);
		} else {
			ST7735S_FillRect(0, C_BIG_Y, LCD_WIDTH, 24, COLOR_BG);
#if CANNOLI_NAME_BROWSE
			if (two) {                   /* NAME BROWSE: the second line under the first (in the bank row) */
				if (!two_next)
					(void)c_split(t, &two_next);
				c_text(t + two_next, 2, (uint8_t)(C_BIG_Y + 4), col, COLOR_BG, 2);
			} else
#endif
			if (length(t) <= 7u)
				c_text(t, 2, C_BIG_Y, col, COLOR_BG, 3);
			else
				c_text(t, 2, (uint8_t)(C_BIG_Y + 4), col, COLOR_BG, 2);   /* NAME SCROLL off: the first 10, 2x */
		}
	}

	/* the frequency under the name (memory mode), then + or - for a repeater (nothing for simplex) and the power
	 * letter, H in yellow or L in blue (Cannoli, Sal 2026-12-28). In VFO mode the frequency is the big line, full at
	 * 3x, so the sign and the letter sit at the right of this line instead. Broadcast FM and receive-only channels: no letter. */
	bool meter_off = v->sig_style == UI_SIG_OFF;   /* Cannoli: DISPLAY, no meter: the frequency 3x, CH and + H under it */
	if (full || vfo != (o->ch == 0) || s->shift != o->shift || s->high_power != o->high_power || s->wfm != o->wfm
	    || s->rx_only != o->rx_only || s->am != o->am || differ(s->mode, o->mode) || (!vfo && (s->freq != o->freq || s->state != o->state))
	    || (meter_off && (s->ch != o->ch || s->builtin != o->builtin))) {
		/* Cannoli (2026-12-29): a mode other than FM (AM, USB, WFM, an app's) takes the letter's place: the chip
		 * transmits FM only, so such a channel has no power to show; receive-only channels show nothing */
		char md[5];
		const char *pw = s->wfm ? "WFM" : s->mode[0] ? (c_copy(md, s->mode, 5), md) : s->am > 1 ? "USB" : s->am ? "AM"
		               : s->rx_only ? "" : s->high_power ? "H" : "L";
		uint16_t pc = s->wfm || s->mode[0] || s->am ? COLOR_INFO : s->high_power ? COLOR_WARN : COLOR_INFO;
		unsigned pl = length(pw), n = (s->shift ? 1u : 0u) + (pl ? 1u : 0u), x, gap = 6u;
		uint8_t sy = C_FREQ_Y;               /* the row the sign and the letter go on */
		if (meter_off && !vfo) {             /* Cannoli: the frequency 3x (2x if it is 8 digits), then the info row */
			const char *f = c_freq(b, tx && s->shift ? (s->shift > 0 ? s->freq + s->offset : s->freq - s->offset) : s->freq);
			ST7735S_FillRect(0, C_FREQ_Y, LCD_WIDTH, 27, COLOR_BG);
			if (length(f) <= 7u)
				c_text(f, 2, (uint8_t)(C_FREQ_Y + 2u), fc, COLOR_BG, 3);
			else
				c_text(f, 2, (uint8_t)(C_FREQ_Y + 6u), fc, COLOR_BG, 2);
			ST7735S_FillRect(0, C_INFO_Y, LCD_WIDTH, 16, COLOR_BG);
			if (!s->builtin && s->ch && v->bottom_mode != UI_BOTTOM_CH) {
				UI_PrintString("CH", 2, C_INFO_Y, COLOR_DIM, COLOR_BG, 2);
				UI_PrintString(UI_FormatDec(c, s->ch, 3), 32, C_INFO_Y, COLOR_TEXT, COLOR_BG, 2);
			}
			sy = C_INFO_Y;
			x = n ? LCD_WIDTH - 2u - (s->shift ? 12u : 0u) - 12u * pl - gap * (n - 1u) : LCD_WIDTH;
		} else
			ST7735S_FillRect(0, C_FREQ_Y, LCD_WIDTH, 16, COLOR_BG);
		if (meter_off && !vfo)
			;                                /* placed above */
		else if (!vfo) {
			/* while transmitting, the frequency really sent on: the repeater shift applied */
			c_text(c_freq(b, tx && s->shift ? (s->shift > 0 ? s->freq + s->offset : s->freq - s->offset) : s->freq),
			       2, C_FREQ_Y, fc, COLOR_BG, 2);
			x = 2u + 12u * length(b);
			unsigned w = (s->shift ? 12u : 0u) + 12u * pl;   /* what follows the frequency, without the gaps */
			if (x + w + 6u * n > LCD_WIDTH)
				gap = 3u;                    /* "462.5625 + H" fits with the smaller gap */
			if (x + w + gap * n > LCD_WIDTH)
				n = 0;                       /* a 9-digit frequency: no room */
			x += gap;
		} else                               /* right-aligned */
			x = n ? LCD_WIDTH - 2u - (s->shift ? 12u : 0u) - 12u * pl - gap * (n - 1u) : LCD_WIDTH;
		if (n && s->shift) {
			UI_PrintString(s->shift > 0 ? "+" : "-", (uint8_t)x, sy, COLOR_INFO, COLOR_BG, 2);
			x += 12u + gap;
		}
		if (n && pl)
			UI_PrintString(pw, (uint8_t)x, sy, pc, COLOR_BG, 2);
	}

	/* the signal, always (Sal, 2026-12-29: the meter stays when the signal goes): the SIG bar here, or the needle
	 * gauge over this row and the middle one. The tags moved: squelch and narrow to the status bar, the mode to the
	 * power letter's place. */
	bool rx = s->state == UI_STATE_RX, was_rx = o->state == UI_STATE_RX;
	bool gauge = v->sig_style == UI_SIG_NEEDLE, was_gauge = !full && s_shown.sig_style == UI_SIG_NEEDLE;
	(void)was_rx;
	if (was_gauge && !gauge)
		ST7735S_FillRect(0, (uint8_t)(C_TAGS_Y + 18u), LCD_WIDTH, 1, COLOR_BG);   /* the one line no row clears */
	if (meter_off)
		;                                    /* Cannoli: DISPLAY, no meter (the 3x frequency and the info row instead) */
	else if (gauge) {
		if (!was_gauge || s->sig != o->sig || s->sig_peak != o->sig_peak)
			c_gauge(s, o, !was_gauge);
	} else if (full || was_gauge || s->sig != o->sig || s->sig_peak != o->sig_peak)
		c_meter(s, o, full || was_gauge);    /* smooth, with the peak; what changed only */

	/* the panel (Cannoli, Sal 2026-12-28): the middle row (CH, or QUAL while receiving, or a notice), a rule, and
	 * the tone row, which stays put so receiving never draws it again */
	if (full && v->bottom_mode != UI_BOTTOM_OFF)   /* Cannoli: no rule with the bottom row off */
		ST7735S_FillRect(0, C_RULE_Y, LCD_WIDTH, 2, COLOR_BAR);
	/* What each row holds, now and as last drawn (Cannoli, Sal 2026-12-29: QUAL never gives way while receiving; a
	 * notice then takes the tone row for its few seconds). Middle: QUAL, a notice or CH; tone row: a notice or the
	 * tone. A full draw counts nothing as drawn. */
	enum { R_NONE, R_QUAL, R_NOTE, R_ROW, R_GAUGE, R_HEARD, R_CNOTE /* Cannoli: a built-in channel's note */ };
	bool notice = v->bottom[0] != 0, noticed = s_shown.bottom[0] != 0;
	bool qual = rx && s->quality > 0 && !gauge, was_qual = !full && was_rx && o->quality > 0 && !was_gauge;
	bool note_changed = differ(v->bottom, s_shown.bottom) || v->bottom_color != s_shown.bottom_color;
	/* Cannoli: the middle row is the bar style's only (the gauge covers it; with the meter off the info row has its
	 * place), so with the gauge or no meter a notice goes to the bottom row */
	bool has_mid = v->sig_style == UI_SIG_BAR;
	int mid = gauge ? R_GAUGE : !has_mid ? R_NONE : qual ? R_QUAL : notice ? R_NOTE : R_ROW;
	int low = (!has_mid || qual) && notice ? R_NOTE : s->note[0] ? R_CNOTE : s->heard[0] ? R_HEARD : R_ROW;   /* a note wins */
	int was_mid = full ? R_NONE : was_gauge ? R_GAUGE : !has_mid ? R_NONE : was_qual ? R_QUAL : noticed ? R_NOTE : R_ROW;
	int was_low = full ? R_NONE : (!has_mid || was_qual) && noticed ? R_NOTE : o->note[0] ? R_CNOTE
	              : o->heard[0] ? R_HEARD : R_ROW;

	if (low == R_NOTE) {
		if (was_low != R_NOTE || note_changed)
			c_notice(C_TONE_Y, v->bottom, v->bottom_color);
	} else if (low == R_CNOTE) {            /* a built-in channel's note in the tone's place, 2x (10 characters) */
		if (was_low != R_CNOTE || differ(s->note, o->note) || s->note_color != o->note_color) {
			ST7735S_FillRect(0, C_TONE_Y, LCD_WIDTH, 16, COLOR_BG);
			c_text(s->note, 2, C_TONE_Y, s->note_color ? s->note_color : COLOR_TEXT, COLOR_BG, 2);
		}
	} else if (low == R_HEARD) {
		if (was_low != R_HEARD || differ(s->heard, o->heard) || s->heard_match != o->heard_match)
			c_heard(s);
	} else if (was_low != R_ROW || s->tone_mode != o->tone_mode || differ(s->tone_tx, o->tone_tx)
	           || differ(s->tone_rx, o->tone_rx) || s->ch != o->ch || s->builtin != o->builtin || vfo != (o->ch == 0)) {
		if (v->bottom_mode == UI_BOTTOM_OFF)  /* Cannoli: DISPLAY, the bottom row off */
			ST7735S_FillRect(0, C_TONE_Y, LCD_WIDTH, 16, COLOR_BG);
		else if (v->bottom_mode == UI_BOTTOM_CH) {   /* Cannoli: the channel number there, large */
			if (vfo || s->builtin)
				ST7735S_FillRect(0, C_TONE_Y, LCD_WIDTH, 16, COLOR_BG);
			else
				c_row(C_TONE_Y, "CH", UI_FormatDec(c, s->ch, 3));
		} else if (s->tone_mode == UI_TMODE_SPLIT)   /* different tones each way: just the word */
			c_row(C_TONE_Y, "TONE", "SPLIT");
		else {
			const char *l = c_tone(c, s);
			c_row(C_TONE_Y, l, c);
		}
	}
	if (mid == R_GAUGE || mid == R_NONE)
		;                                    /* the gauge has the row (drawn above), or there is none (meter off) */
	else if (mid == R_QUAL) {
		if (was_mid != R_QUAL || s->quality != o->quality || s->noise_dbg != o->noise_dbg)
			c_quality(s, was_mid != R_QUAL, o->quality);
	} else if (mid == R_NOTE) {
		if (was_mid != R_NOTE || note_changed)
			c_notice(C_MID_Y, v->bottom, v->bottom_color);
	} else if (was_mid != R_ROW || vfo != (o->ch == 0) || s->ch != o->ch || s->builtin != o->builtin) {
		if (vfo || s->builtin || v->bottom_mode == UI_BOTTOM_CH)   /* Cannoli: CH not twice */
			ST7735S_FillRect(0, C_MID_Y, LCD_WIDTH, 16, COLOR_BG);
		else
			c_row(C_MID_Y, "CH", UI_FormatDec(c, s->ch, 3));
	}
}

/* ------------------------------------------------------------------------------------------- whole screen */
void UI_MainDraw(const UiMain_t *v, bool full)
{
	/* Cannoli: the single view is drawn large (draw_cannoli), scanning too (Sal, 2026-12-29: was upstream's panel) */
	bool cannoli = v->single;
	if (cannoli) {
		if (!s_cannoli_shown || v->active != s_shown.active || v->sig_style != s_shown.sig_style
		    || v->bottom_mode != s_shown.bottom_mode)   /* transmitting no longer redraws it all; a new layout does */
			full = true;
		if (full)
			ST7735S_FillRect(0, 0, LCD_WIDTH, LCD_HEIGHT, COLOR_BG);
		draw_cannoli(v, full);
		s_cannoli_shown = true;
		s_shown = *v;
		return;
	}
	if (s_cannoli_shown) {                   /* back from the Cannoli view: upstream's layout from scratch */
		full = true;
		s_cannoli_shown = false;
	}
	/* the one side shown has changed, or the layout has: everything again */
	if (v->single != s_shown.single || (v->single && v->active != s_shown.active))
		full = true;
	if (full)
		ST7735S_FillRect(0, 0, LCD_WIDTH, LCD_HEIGHT, COLOR_BG);
	draw_status(v, full);
	if (v->single) {
		if (full)                            /* the line over the bottom text, where side B's panel ends */
			ST7735S_FillRect(0, PANEL_Y0 + 2 * PANEL_H + PANEL_GAP - 1, LCD_WIDTH, 1, COLOR_BAR);
		draw_side(v, v->active, full);
	} else {
		draw_side(v, 0, full);
		draw_side(v, 1, full);
	}
	bool text = full || differ(v->bottom, s_shown.bottom) || v->bottom_color != s_shown.bottom_color;
	if (text)
		UI_PrintPadded(v->bottom, 0, BOTTOM_Y + 2, v->bottom_color, COLOR_BG, 21);
	if (v->mic && (text || v->mic != s_shown.mic))
		draw_mic((int8_t)(v->mic - 1), mic_x(v->bottom));
	else if (!v->mic && s_shown.mic && !text)
		ST7735S_FillRect(mic_x(s_shown.bottom), BOTTOM_Y + 2, MIC_SEGS * 3, 7, COLOR_BG);
	s_shown = *v;
}
