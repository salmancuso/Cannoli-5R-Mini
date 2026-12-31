/* PC preview of the screens: src/ui/screen_main.c and screen_menu.c drawn into a framebuffer through a stand-in LCD, for a few
 * made-up scenes. tests/ui_preview.py builds it, checks the drawing stays on screen, and writes PNGs. */
#include <stdio.h>
#include <string.h>
#include "driver/extflash.h"
#include "driver/st7735s.h"
#include "ui/screen_main.h"
#include "ui/screen_banks.h"             /* Cannoli: the bank picker */
#include "app/lists.h"                  /* Cannoli: the built-in lists */
#include "ui/screen_menu.h"
#include "ui/screen_apps.h"
#include "ui/theme.h"
#include "ui/status.h"
#include "ui/helper.h"
#include "app/apps.h"
#include "app/app.h"
#include "app/keys.h"
#include "driver/system.h"

/* no font installed: the previews draw channel names with the built-in font */
void EXTFLASH_Read(uint32_t addr, uint8_t *b, uint32_t n) { (void)addr; memset(b, 0xFF, n); }
unsigned THEME_FontGet(void) { return 0; }
unsigned THEME_SysFontGet(void) { return 0; }

bool test_pins[128];
static uint16_t fb[LCD_HEIGHT][LCD_WIDTH];
static uint8_t wx, wy, ww, wh;
static unsigned wpos, bad, drawn;        /* drawn: pixels written since it was last set to 0 */

void ST7735S_SetWindow(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
{
	if (!w || !h || x + w > LCD_WIDTH || y + h > LCD_HEIGHT) {
		bad++;
		printf("off screen: window %u,%u %ux%u\n", x, y, w, h);
	}
	wx = x; wy = y; ww = w; wh = h; wpos = 0;
}

void ST7735S_PushPixel(uint16_t c)
{
	unsigned x = wx + wpos % ww, y = wy + wpos / ww;
	if (wpos >= (unsigned)ww * wh || x >= LCD_WIDTH || y >= LCD_HEIGHT)
		bad++;
	else
		fb[y][x] = c;
	drawn++;
	wpos++;
}

void ST7735S_End(void)
{
	if (wpos != (unsigned)ww * wh) {
		bad++;
		printf("window %u,%u %ux%u ended after %u pixels\n", wx, wy, ww, wh, wpos);
	}
}

void ST7735S_FillRect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint16_t c)
{
	ST7735S_SetWindow(x, y, w, h);
	for (unsigned n = (unsigned)w * h; n; n--)
		ST7735S_PushPixel(c);
}

/* the WEATHER and HEARD apps (the real files) with a made-up receiver and list */
uint16_t gAppTickMs = 10;
uint32_t gAppsUptimeMs = 400000u, gAppsTune;
int      gAppsChannel;
static uint32_t listening;
void     RADIO_ProbeBegin(void) {}
void     RADIO_ProbeEnd(void) {}
void     RADIO_ProbeListen(uint32_t f) { listening = f; }
uint16_t RADIO_ProbeLevel(void) { return 150; }
uint8_t RADIO_Quality(void) { return 64; }   /* Cannoli: WEATHER's QUAL bar in the preview */
static unsigned probe_n;
uint16_t RADIO_ProbeRssi(uint32_t f, uint16_t us)
{
	(void)us;
	if (f >= 14600000u && f < 14700000u) {   /* for the WATERFALL: noise, a steady carrier, two that come and go */
		unsigned t = probe_n++ / 64u, x = (f - 14600000u) / 1250u;
		unsigned n = 60u + (probe_n * 2654435761u >> 28) / 2u;
		if (x == 60u || (x >= 37u && x <= 39u && t % 24u > 13u) || (x >= 70u && x <= 71u && t % 17u < 6u))
			return (uint16_t)(n + (x == 38u ? 56u : x == 37u || x == 39u ? 24u : 44u));
		return (uint16_t)n;
	}
	return f == 16247500u ? 150 : 60;
}
void     RADIO_Beep(uint16_t hz, uint16_t ms) { (void)hz; (void)ms; }
uint16_t RADIO_StepAt(uint8_t i) { (void)i; return 1250; }
uint8_t  RADIO_StepN(void) { return 8; }
Vfo_t    gVfo;
void     SYSTEM_WatchdogClear(void) {}
char *APPS_PutInt(char *b, int v) { return b + sprintf(b, "%d", v); }
char *APPS_FormatMhz(char *b, uint32_t f) { return b + sprintf(b, "%u.%03u", (unsigned)(f / 100000u), (unsigned)(f / 100u % 1000u)); }
static int n_heard = 4;
void APP_TimerSet(uint8_t which, const AppTimer_t *t) { (void)which; (void)t; }
bool APP_Heard(int i, Reception_t *h)
{
	static const Reception_t H[4] = { { 46256250u, 395000u, 4000u, -1, 0 }, { 14652000u, 370000u, 63000u, -1, 1 },
	                                  { 46271250u, 200000u, 12000u, 21, 0 }, { 14694000u, 20000u, 125000u, 998, 1 } };
	if (i < 0 || i >= n_heard)
		return false;
	*h = H[i];
	return true;
}
void APP_HeardClear(void) { n_heard = 0; }

/* Cannoli: the bank picker's names, as app.c banks_name gives them (row 0 is ALL) */
static void bank_name(unsigned row, char out[13])
{
	static const char *const N[] = { "ALL", "TROOP 2233", "LOCAL RPT", "SIMPLEX", "NOAA WX", "CAMP", "FINDS",
	                                 "FIELD DAY", "JOTA COMS", "ARES NET", "HI-SIERRA", "BAY AREA RPT", "MARS" };
	snprintf(out, 13, "%s", row < sizeof N / sizeof N[0] ? N[row] : "?");
}

/* Cannoli: the picker with the built-in lists after the user's banks */
static void bank_name2(unsigned row, char out[13])
{
	static const char *const N[] = { "ALL", "MURS", "GMRS", "TROOP 2233", "WEATHER", "MARINE", "RAILROAD", "AIR" };
	snprintf(out, 13, "%s", row < sizeof N / sizeof N[0] ? N[row] : "?");
}

static void dump(const char *path)
{
	FILE *f = fopen(path, "wb");
	fprintf(f, "P6\n%d %d\n255\n", LCD_WIDTH, LCD_HEIGHT);
	for (int y = 0; y < LCD_HEIGHT; y++)
		for (int x = 0; x < LCD_WIDTH; x++) {
			uint16_t c = fb[y][x];
			unsigned char px[3] = { (unsigned char)((c >> 11) << 3), (unsigned char)(((c >> 5) & 63) << 2),
			                        (unsigned char)((c & 31) << 3) };
			fwrite(px, 1, 3, f);
		}
	fclose(f);
}

static void side(UiSide_t *s, uint32_t f, const char *label, int tone_kind, const char *tone)
{
	memset(s, 0, sizeof *s);
	s->freq = f;
	strcpy(s->label, label);
	s->tone_kind = (uint8_t)tone_kind;
	strcpy(s->tone, tone);
	s->meter = -1;
}

int main(int argc, char **argv)
{
	gUiStatus.battery = 3;                   /* the apps' bars: battery icon, F on in the FM radio */
	const char *dir = argc > 1 ? argv[1] : ".";
	char path[512];
	UiMain_t v;

	memset(&v, 0, sizeof v);
	side(&v.side[0], 14652000u, "", UI_TONE_NONE, "");
	side(&v.side[1], 44600625u, "CH-003 PMR3", UI_TONE_CTCSS, "88.5");
	v.side[0].high_power = true;
	v.side[1].narrow = true;
	v.side[0].meter = 1;
	v.side[0].squelch = 3; v.side[1].squelch = 5; v.battery = 3;
	v.bottom[0] = 0;
	v.bottom_color = COLOR_DIM;
	UI_MainDraw(&v, true);
	snprintf(path, sizeof path, "%s/main_idle.ppm", dir);
	dump(path);
	{
		/* Cannoli: the large single view (docs/mockups/screen-guide-v2.pdf, pages 1-4) */
		static const struct {
			const char *file, *name, *bank, *tone, *bottom, *entry, *tx, *rx;
			uint8_t tmode;
			uint32_t freq, offset;
			uint16_t ch;
			int8_t shift, meter;
			uint8_t state, tone_kind, squelch;
			bool high, narrow, rx_only;
		} C[] = {
			{ "cannoli_memory", "2M CALL", "TROOP 2233", "", "", "", "", "", UI_TMODE_OFF, 14652000u, 0, 1, 0, -1, UI_STATE_IDLE, UI_TONE_NONE, 2, true, false, false },
			{ "cannoli_vfo", "", "", "", "", "", "", "", UI_TMODE_OFF, 14710500u, 60000u, 0, 1, -1, UI_STATE_IDLE, UI_TONE_NONE, 2, true, false, false },
			{ "cannoli_rx", "W6PIY", "LOCAL RPT", "151.4", "", "", "151.4", "", UI_TMODE_TONE, 14739000u, 60000u, 5, 1, 5, UI_STATE_RX, UI_TONE_CTCSS, 2, true, false, false },
			{ "cannoli_tx", "W6PIY", "LOCAL RPT", "151.4", "" /* Cannoli: no TX timer */, "", "151.4", "", UI_TMODE_TONE, 14739000u, 60000u, 5, 1, 7, UI_STATE_TX, UI_TONE_CTCSS, 2, true, false, false },
			{ "cannoli_notice", "MARINE16", "MARINE", "", "NO TX: NOT HAM BAND", "", "", "", UI_TMODE_OFF, 15680000u, 0, 16, 0, -1, UI_STATE_IDLE, UI_TONE_NONE, 3, false, false, true },
			{ "cannoli_entry", "2M CALL", "TROOP 2233", "", "", "146.5--  ", "", "", UI_TMODE_OFF, 14652000u, 0, 1, 0, -1, UI_STATE_IDLE, UI_TONE_NONE, 2, true, false, false },
			{ "cannoli_noname", "", "", "D023N", "", "", "D023N", "D023N", UI_TMODE_DCS, 46256250u, 0, 58, 0, -1, UI_STATE_IDLE, UI_TONE_DCS, 4, false, true, false },
			{ "cannoli_tsq", "CAMP", "SIMPLEX", "100.0", "", "", "100.0", "100.0", UI_TMODE_TSQ, 14655000u, 0, 12, 0, -1, UI_STATE_IDLE, UI_TONE_CTCSS, 2, true, false, false },
			{ "cannoli_split", "K6XYZ", "LOCAL RPT", "D023N/100.0", "", "", "100.0", "D023N", UI_TMODE_SPLIT, 44210000u, 500000u, 9, 1, -1, UI_STATE_IDLE, UI_TONE_DCS, 2, true, false, false },
		};
		for (unsigned i = 0; i < sizeof C / sizeof C[0]; i++) {
			UiMain_t c;
			memset(&c, 0, sizeof c);
			side(&c.side[0], C[i].freq, "", C[i].tone_kind, C[i].tone);
			strcpy(c.side[0].name, C[i].name);
			strcpy(c.side[0].bank, C[i].bank);
			c.side[0].ch = C[i].ch;
			c.side[0].offset = C[i].offset;
			c.side[0].shift = C[i].shift;
			c.side[0].meter = C[i].meter;
			c.side[0].state = C[i].state;
			c.side[0].squelch = C[i].squelch;
			c.side[0].high_power = C[i].high;
			c.side[0].narrow = C[i].narrow;
			c.side[0].rx_only = C[i].rx_only;
			c.side[0].tone_mode = C[i].tmode;
			strcpy(c.side[0].tone_tx, C[i].tx);
			strcpy(c.side[0].tone_rx, C[i].rx);
			c.single = true;
			c.battery = 3;
			strcpy(c.bottom, C[i].bottom);
			c.bottom_color = C[i].state == UI_STATE_TX ? COLOR_TX : C[i].rx_only ? COLOR_TX : COLOR_DIM;
			strcpy(c.entry, C[i].entry);
			UI_MainDraw(&c, true);
			snprintf(path, sizeof path, "%s/%s.ppm", dir, C[i].file);
			dump(path);
		}
		{
			/* Cannoli: starting and stopping transmit draws only what changes, and ends up as a full draw would */
			static uint16_t part[LCD_HEIGHT][LCD_WIDTH];
			UiMain_t idle, tx;
			unsigned start, stop;
			memset(&idle, 0, sizeof idle);
			side(&idle.side[0], 14739000u, "", UI_TONE_CTCSS, "151.4");
			strcpy(idle.side[0].name, "W6PIY");
			strcpy(idle.side[0].bank, "LOCAL RPT");
			strcpy(idle.side[0].tone_tx, "151.4");
			idle.side[0].tone_mode = UI_TMODE_TONE;
			idle.side[0].ch = 5; idle.side[0].shift = 1; idle.side[0].offset = 60000u;
			idle.side[0].high_power = true; idle.side[0].squelch = 2;
			idle.single = true; idle.battery = 3; idle.bottom_color = COLOR_DIM;
			tx = idle;
			tx.side[0].state = UI_STATE_TX;
			tx.side[0].meter = 7;
			strcpy(tx.bottom, "TX 0:01");
			tx.bottom_color = COLOR_TX;
			UI_MainDraw(&idle, true);
			drawn = 0;
			UI_MainDraw(&tx, false);
			start = drawn;
			memcpy(part, fb, sizeof fb);
			UI_MainDraw(&tx, true);
			if (memcmp(part, fb, sizeof fb)) { printf("cannoli: TX start differs from a full draw\n"); bad++; }
			drawn = 0;
			UI_MainDraw(&idle, false);
			stop = drawn;
			memcpy(part, fb, sizeof fb);
			UI_MainDraw(&idle, true);
			if (memcmp(part, fb, sizeof fb)) { printf("cannoli: TX stop differs from a full draw\n"); bad++; }
			printf("cannoli TX redraw in pixels: start %u, stop %u (the whole screen is %u)\n", start, stop,
			       (unsigned)(LCD_WIDTH * LCD_HEIGHT));
		}
		{
			/* Cannoli: the bank picker (ui/screen_banks.h): a few banks, a long list scrolled, and a move drawn
			 * partly that must end up as a full draw would */
			static uint16_t part[LCD_HEIGHT][LCD_WIDTH];
			UiBanks_t b;
			unsigned moved;

			memset(&b, 0, sizeof b);
			b.name = bank_name;
			b.rows = 6; b.current = 1; b.sel = 1; b.top = 0;
			strcpy(b.right, "12 CH");
			UI_BanksDraw(&b, true);
			snprintf(path, sizeof path, "%s/cannoli_banks.ppm", dir);
			dump(path);
			b.sel = 0;
			strcpy(b.right, "71 CH");
			UI_BanksDraw(&b, true);
			snprintf(path, sizeof path, "%s/cannoli_banks_all.ppm", dir);
			dump(path);
			b.rows = 13; b.current = 2; b.sel = 10;
			b.top = UI_BanksTop(b.sel, 0);
			strcpy(b.right, "8 CH");
			UI_BanksDraw(&b, true);
			snprintf(path, sizeof path, "%s/cannoli_banks_scrolled.ppm", dir);
			dump(path);
			drawn = 0;
			b.sel = 9;
			b.top = UI_BanksTop(b.sel, b.top);
			strcpy(b.right, "125 CH");
			UI_BanksDraw(&b, false);
			moved = drawn;
			memcpy(part, fb, sizeof fb);
			UI_BanksDraw(&b, true);
			if (memcmp(part, fb, sizeof fb)) { printf("cannoli: bank picker move differs from a full draw\n"); bad++; }
			printf("cannoli bank picker move in pixels: %u\n", moved);
		}
		{
			/* Cannoli: receiving without the timer: the meter with its peak mark, and the QUAL bar on the second
			 * row; then a run of readings drawn partly, which must end up as full draws would */
			static uint16_t part[LCD_HEIGHT][LCD_WIDTH];
			static const struct { const char *file; uint8_t sig, peak, quality; } R[] = {
				{ "cannoli_rx_weak_clean", 23, 0, 88 },   /* weak but clean: short bar, QUAL green */
				{ "cannoli_rx_strong_noisy", 86, 0, 27 }, /* strong but noisy (multipath): QUAL red */
				{ "cannoli_rx_peak_held", 41, 79, 57 },   /* faded since its peak: white mark held, QUAL yellow */
			};
			static const uint8_t RUN[][3] = { { 10, 10, 35 }, { 37, 37, 61 }, { 66, 66, 83 }, { 59, 66, 79 },
			                                  { 30, 66, 48 }, { 91, 91, 97 }, { 1, 91, 5 } };
			UiMain_t r, prev;
			unsigned px = 0;

			memset(&r, 0, sizeof r);
			side(&r.side[0], 14739000u, "", UI_TONE_CTCSS, "151.4");
			strcpy(r.side[0].name, "W6PIY");
			strcpy(r.side[0].bank, "LOCAL RPT");
			strcpy(r.side[0].tone_tx, "151.4");
			r.side[0].tone_mode = UI_TMODE_TONE;
			r.side[0].ch = 5; r.side[0].shift = 1; r.side[0].offset = 60000u;
			r.side[0].high_power = true; r.side[0].squelch = 2;
			r.side[0].state = UI_STATE_RX;
			r.single = true; r.battery = 3; r.bottom_color = COLOR_DIM;
			for (unsigned i = 0; i < sizeof R / sizeof R[0]; i++) {
				r.side[0].meter = 5;
				r.side[0].sig = R[i].sig;
				r.side[0].sig_peak = R[i].peak;
				r.side[0].quality = R[i].quality;
				UI_MainDraw(&r, true);
				snprintf(path, sizeof path, "%s/%s.ppm", dir, R[i].file);
				dump(path);
			}
			/* Cannoli: a notice while receiving, and a calibration build's raw noise in the label's place */
			r.side[0].sig = 70; r.side[0].sig_peak = 80; r.side[0].quality = 45;
			strcpy(r.bottom, "DTMF A");
			r.bottom_color = COLOR_WARN;
			UI_MainDraw(&r, true);
			snprintf(path, sizeof path, "%s/cannoli_rx_notice.ppm", dir);
			dump(path);
			r.bottom[0] = 0;
			r.bottom_color = COLOR_DIM;
			r.side[0].noise_dbg = 1 + 23;
			UI_MainDraw(&r, true);
			snprintf(path, sizeof path, "%s/cannoli_rx_noise_dbg.ppm", dir);
			dump(path);
			r.side[0].noise_dbg = 0;
			prev = r;
			prev.side[0].state = UI_STATE_IDLE;
			prev.side[0].meter = -1; prev.side[0].sig = 0; prev.side[0].sig_peak = 0; prev.side[0].quality = 0;
			UI_MainDraw(&prev, true);
			for (unsigned i = 0; i <= sizeof RUN / sizeof RUN[0]; i++) {
				UiMain_t now = r;
				if (i < sizeof RUN / sizeof RUN[0]) {
					now.side[0].sig = RUN[i][0];
					now.side[0].sig_peak = RUN[i][1];
					now.side[0].quality = RUN[i][2];
					if (i == 2 || i == 3)        /* Cannoli: a notice while receiving goes to the tone row */
						strcpy(now.bottom, i == 2 ? "DTMF A" : "DTMF AD");
					now.side[0].noise_dbg = i >= 4 ? (uint8_t)(1 + 60 - RUN[i][2] / 2) : 0;
				} else
					now = prev;                  /* the signal ends: back to the idle screen */
				drawn = 0;
				UI_MainDraw(&now, false);
				px += drawn;
				memcpy(part, fb, sizeof fb);
				UI_MainDraw(&now, true);
				if (memcmp(part, fb, sizeof fb)) { printf("cannoli: RX bars step %u differs from a full draw\n", i); bad++; }
				UI_MainDraw(&now, false);        /* s_shown is now this step */
			}
			printf("cannoli RX bars: %u pixels over %u partial draws\n", px, (unsigned)(sizeof RUN / sizeof RUN[0]) + 1u);
		}
		{
			/* Cannoli: the needle gauge (sig_style UI_SIG_NEEDLE): weak, S9+20, a peak held; then a run of partial draws
			 * through readings, a notice, a switch to the bar and back, and the end of the signal */
			static uint16_t part[LCD_HEIGHT][LCD_WIDTH];
			static const struct { const char *file; uint8_t sig, peak; } G[] = {
				{ "cannoli_needle_weak", 18, 0 },
				{ "cannoli_needle_s9plus", 64, 0 },
				{ "cannoli_needle_peak", 33, 70 },
			};
			static const struct { uint8_t sig, peak, style; const char *note; } GR[] = {
				{ 10, 10, 1, "" }, { 30, 30, 1, "" }, { 55, 55, 1, "" }, { 47, 55, 1, "DTMF 1" }, { 47, 55, 1, "" },
				{ 80, 80, 0, "" }, { 76, 80, 1, "" }, { 2, 80, 1, "" }, { 40, 80, 1, "" }, { 42, 80, 1, "DTMF 2" },
			};
			UiMain_t g, idle;
			unsigned px = 0;

			memset(&g, 0, sizeof g);
			side(&g.side[0], 14739000u, "", UI_TONE_CTCSS, "151.4");
			strcpy(g.side[0].name, "W6PIY");
			strcpy(g.side[0].bank, "LOCAL RPT");
			strcpy(g.side[0].tone_tx, "151.4");
			g.side[0].tone_mode = UI_TMODE_TONE;
			g.side[0].ch = 5; g.side[0].shift = 1; g.side[0].offset = 60000u;
			g.side[0].high_power = true; g.side[0].squelch = 2;
			g.single = true; g.battery = 3; g.bottom_color = COLOR_DIM;
			g.sig_style = UI_SIG_NEEDLE;
			idle = g;
			g.side[0].state = UI_STATE_RX;
			for (unsigned i = 0; i < sizeof G / sizeof G[0]; i++) {
				g.side[0].sig = G[i].sig;
				g.side[0].sig_peak = G[i].peak;
				UI_MainDraw(&g, true);
				snprintf(path, sizeof path, "%s/%s.ppm", dir, G[i].file);
				dump(path);
			}
			{                                    /* Cannoli: idle with the meter kept: noise floor, last signal's peak */
				UiMain_t q = idle;
				q.side[0].sig = 4; q.side[0].sig_peak = 66;
				UI_MainDraw(&q, true);
				snprintf(path, sizeof path, "%s/cannoli_needle_idle.ppm", dir);
				dump(path);
				q.sig_style = UI_SIG_BAR;
				UI_MainDraw(&q, true);
				snprintf(path, sizeof path, "%s/cannoli_bar_idle.ppm", dir);
				dump(path);
				memset(&q, 0, sizeof q);         /* an air band channel: AM in the power letter's place */
				side(&q.side[0], 12180000u, "", UI_TONE_NONE, "");
				strcpy(q.side[0].name, "SJC TWR");
				strcpy(q.side[0].bank, "AIR");
				q.side[0].ch = 112; q.side[0].am = 1; q.side[0].squelch = 3;
				q.side[0].state = UI_STATE_RX; q.side[0].sig = 38; q.side[0].sig_peak = 45;
				q.single = true; q.battery = 3; q.bottom_color = COLOR_DIM; q.sig_style = UI_SIG_NEEDLE;
				UI_MainDraw(&q, true);
				snprintf(path, sizeof path, "%s/cannoli_needle_am.ppm", dir);
				dump(path);
			}
			{                                    /* Cannoli: the tone heard (test build): yellow, and green when it matches */
				UiMain_t h = g;
				h.side[0].sig = 52; h.side[0].sig_peak = 60;
				strcpy(h.side[0].tone_tx, ""); h.side[0].tone_mode = UI_TMODE_OFF;
				strcpy(h.side[0].heard, "100.0");
				UI_MainDraw(&h, true);
				snprintf(path, sizeof path, "%s/cannoli_heard_yellow.ppm", dir);
				dump(path);
				strcpy(h.side[0].heard, "D023N");
				UI_MainDraw(&h, true);
				snprintf(path, sizeof path, "%s/cannoli_heard_dcs.ppm", dir);
				dump(path);
				h = g;
				h.side[0].sig = 52; h.side[0].sig_peak = 60;
				strcpy(h.side[0].heard, "151.4"); h.side[0].heard_match = true;
				UI_MainDraw(&h, true);
				snprintf(path, sizeof path, "%s/cannoli_heard_match.ppm", dir);
				dump(path);
			}
			g.sig_style = UI_SIG_BAR;            /* the other setting: the SIG bar, CH under it (no QUAL) */
			UI_MainDraw(&g, true);
			snprintf(path, sizeof path, "%s/cannoli_bar_peak.ppm", dir);
			dump(path);
			g.sig_style = UI_SIG_NEEDLE;
			UI_MainDraw(&idle, true);
			for (unsigned i = 0; i <= sizeof GR / sizeof GR[0]; i++) {
				UiMain_t now = g;
				if (i < sizeof GR / sizeof GR[0]) {
					now.side[0].sig = GR[i].sig;
					now.side[0].sig_peak = GR[i].peak;
					now.sig_style = GR[i].style;
					strcpy(now.bottom, GR[i].note);
					if (i >= 8)                  /* Cannoli: a tone heard, then a notice over it */
						strcpy(now.side[0].heard, "100.0");
				} else
					now = idle;
				drawn = 0;
				UI_MainDraw(&now, false);
				px += drawn;
				memcpy(part, fb, sizeof fb);
				UI_MainDraw(&now, true);
				if (memcmp(part, fb, sizeof fb)) { printf("cannoli: needle step %u differs from a full draw\n", i); bad++; }
			}
			printf("cannoli needle: %u pixels over %u partial draws\n", px, (unsigned)(sizeof GR / sizeof GR[0]) + 1u);
		}
		{
			/* Cannoli: the built-in lists (docs/CANNOLI-KEYS-MENUS.md): the picker with them in blue, and their channels
			 * as the main screen shows them: receive only, the note in the tone's place */
			static const struct {
				const char *file, *bank, *name, *note;
				uint32_t freq; uint16_t ch; uint8_t am, narrow, state, sig, peak, style; uint16_t color;
			} L[] = {
				{ "cannoli_list_wx", "WEATHER", "WX 1", "NOAA WX", 16255000u, 1, 0, 0, UI_STATE_RX, 62, 66, UI_SIG_NEEDLE, 0 },
				{ "cannoli_list_marine16", "MARINE", "CH 16", "DISTRESS", 15680000u, 16, 0, 0, UI_STATE_IDLE, 0, 0, UI_SIG_NEEDLE, COLOR_WARN },
				{ "cannoli_list_aar", "RAILROAD", "AAR 07", "RAILROAD", 16021500u, 7, 0, 1, UI_STATE_RX, 35, 40, UI_SIG_BAR, 0 },
				{ "cannoli_list_eot", "RAILROAD", "EOT", "END TRAIN", 45793750u, 92, 0, 1, UI_STATE_RX, 48, 52, UI_SIG_NEEDLE, 0 },
				{ "cannoli_list_guard", "AIR", "GUARD", "EMERGENCY", 12150000u, 1, 1, 0, UI_STATE_IDLE, 0, 0, UI_SIG_NEEDLE, COLOR_WARN },
				{ "cannoli_list_fingers", "AIR", "FINGERS", "PILOT CHAT", 12345000u, 6, 1, 0, UI_STATE_RX, 40, 45, UI_SIG_BAR, 0 },
			};
			UiBanks_t b;

			/* the tables themselves (app/lists.c, from docs/BUILT-IN-LISTS.md) */
			{
				const ListCh_t *e;
				unsigned want[LISTS_COUNT] = { 7, 52, 103, 6 };
				for (unsigned l = 0; l < LISTS_COUNT; l++) {
					if (LISTS_Size(l) != want[l]) { printf("lists: %s has %u channels\n", LISTS_Name(l), LISTS_Size(l)); bad++; }
					for (unsigned i = 0; i < LISTS_Size(l); i++) {
						e = LISTS_Get(l, i);
						if (!e || strlen(e->name) > 8 || strlen(e->note) > 10 || !e->freq) {
							printf("lists: %s %u bad\n", LISTS_Name(l), i); bad++;
						}
					}
				}
				e = LISTS_Get(1, 13);
				if (!e || strcmp(e->name, "CH 16") || e->freq != 15680000u || !(e->flags & LIST_WARN)) { printf("lists: CH 16\n"); bad++; }
				e = LISTS_Get(2, 0);
				if (!e || strcmp(e->name, "CH 001") || e->freq != 15957000u) { printf("lists: CH 001\n"); bad++; }
				e = LISTS_Get(2, 96);
				if (!e || strcmp(e->name, "CH 097") || e->freq != 16156500u) { printf("lists: CH 097\n"); bad++; }
				e = LISTS_Get(0, 0);
				if (!e || e->freq != 16255000u) { printf("lists: WX 1\n"); bad++; }
				if (LISTS_Get(3, 6) || strcmp(LISTS_Name(3), "AIR")) { printf("lists: AIR end\n"); bad++; }
			}
			memset(&b, 0, sizeof b);
			b.name = bank_name2;
			b.rows = 8; b.builtin = 4; b.current = 5; b.sel = 5;
			b.top = UI_BanksTop(b.sel, 0);
			strcpy(b.right, "57 CH");
			UI_BanksDraw(&b, true);
			snprintf(path, sizeof path, "%s/cannoli_list_picker.ppm", dir);
			dump(path);
			for (unsigned i = 0; i < sizeof L / sizeof L[0]; i++) {
				UiMain_t m;
				memset(&m, 0, sizeof m);
				side(&m.side[0], L[i].freq, "", UI_TONE_NONE, "");
				strcpy(m.side[0].bank, L[i].bank);
				strcpy(m.side[0].name, L[i].name);
				strcpy(m.side[0].note, L[i].note);
				m.side[0].note_color = L[i].color;
				m.side[0].ch = L[i].ch; m.side[0].am = L[i].am; m.side[0].narrow = L[i].narrow;
				m.side[0].rx_only = true; m.side[0].squelch = 1;
				m.side[0].builtin = true;
				m.side[0].state = L[i].state; m.side[0].sig = L[i].sig; m.side[0].sig_peak = L[i].peak;
				m.single = true; m.battery = 3; m.bottom_color = COLOR_DIM; m.sig_style = L[i].style;
				UI_MainDraw(&m, true);
				snprintf(path, sizeof path, "%s/%s.ppm", dir, L[i].file);
				dump(path);
			}
		}
		{
			/* Cannoli: scanning in the large view (Sal, 2026-12-29): the yellow SCANNING bar; moving, stopped on a
			 * signal, the 5 s pause after it ("RESUME 5"), a built-in list, VFO; then partial draws in and out */
			static uint16_t part[LCD_HEIGHT][LCD_WIDTH];
			static const struct {
				const char *file, *bank, *name, *note, *bottom;
				uint32_t freq; uint16_t ch; uint8_t state, sig, peak, style, narrow, builtin;
			} S[] = {
				{ "cannoli_scan_moving", "TROOP 2233", "CAMP", "", "", 14655000u, 12, UI_STATE_IDLE, 0, 0, UI_SIG_NEEDLE, 0, 0 },
				{ "cannoli_scan_signal", "TROOP 2233", "2M CALL", "", "", 14652000u, 1, UI_STATE_RX, 58, 60, UI_SIG_NEEDLE, 0, 0 },
				{ "cannoli_scan_resume", "TROOP 2233", "2M CALL", "", "RESUME 5", 14652000u, 1, UI_STATE_IDLE, 0, 60, UI_SIG_NEEDLE, 0, 0 },
				{ "cannoli_scan_rail", "RAILROAD", "CH 020", "RAILROAD", "", 16041000u, 20, UI_STATE_IDLE, 0, 0, UI_SIG_BAR, 1, 1 },
				{ "cannoli_scan_vfo", "", "", "", "", 14598000u, 0, UI_STATE_IDLE, 0, 0, UI_SIG_NEEDLE, 0, 0 },
			};
			UiMain_t prevs;
			unsigned px = 0;

			for (unsigned i = 0; i < sizeof S / sizeof S[0]; i++) {
				UiMain_t m;
				memset(&m, 0, sizeof m);
				side(&m.side[0], S[i].freq, "", UI_TONE_NONE, "");
				strcpy(m.side[0].bank, S[i].bank);
				strcpy(m.side[0].name, S[i].name);
				strcpy(m.side[0].note, S[i].note);
				m.side[0].ch = S[i].ch; m.side[0].narrow = S[i].narrow; m.side[0].builtin = S[i].builtin;
				m.side[0].rx_only = S[i].builtin; m.side[0].high_power = !S[i].builtin; m.side[0].squelch = 1;
				m.side[0].state = S[i].state; m.side[0].sig = S[i].sig; m.side[0].sig_peak = S[i].peak;
				m.single = true; m.battery = 3; m.sig_style = S[i].style; m.scan = true;
				m.scan_hold = S[i].state == UI_STATE_RX || S[i].bottom[0];
				strcpy(m.bottom, S[i].bottom);
				m.bottom_color = COLOR_WARN;
				UI_MainDraw(&m, true);
				snprintf(path, sizeof path, "%s/%s.ppm", dir, S[i].file);
				dump(path);
				if (i == 0)
					prevs = m;
			}
			/* idle -> scanning -> signal -> pause -> scanning -> stopped: each partial draw ends as a full one */
			{
				UiMain_t seq[5];
				seq[0] = prevs; seq[0].scan = false;
				seq[1] = prevs;
				seq[2] = prevs; seq[2].side[0].state = UI_STATE_RX; seq[2].side[0].sig = 50; seq[2].side[0].sig_peak = 50; seq[2].scan_hold = true;
				seq[3] = seq[2]; seq[3].side[0].state = UI_STATE_IDLE; seq[3].side[0].sig = 0; strcpy(seq[3].bottom, "RESUME 3");
				seq[4] = prevs; seq[4].scan = false;
				UI_MainDraw(&seq[0], true);
				for (unsigned i = 1; i < 5; i++) {
					drawn = 0;
					UI_MainDraw(&seq[i], false);
					px += drawn;
					memcpy(part, fb, sizeof fb);
					UI_MainDraw(&seq[i], true);
					if (memcmp(part, fb, sizeof fb)) { printf("cannoli: scan step %u differs from a full draw\n", i); bad++; }
				}
				printf("cannoli scan: %u pixels over 4 partial draws\n", px);
			}
		}
		{
			/* Cannoli: DISPLAY layouts (Sal, 2026-12-30): SIG METER needle / bar / off and BOTTOM ROW tone / CH / off;
			 * with the meter off the frequency is 3x with CH and + H under it. Then partial draws in the meter-off layout. */
			static uint16_t part[LCD_HEIGHT][LCD_WIDTH];
			static const struct { const char *file; uint8_t style, bottom, state, vfo; } D[] = {
				{ "cannoli_disp_needle_tone", UI_SIG_NEEDLE, UI_BOTTOM_TONE, UI_STATE_RX, 0 },
				{ "cannoli_disp_bar_tone", UI_SIG_BAR, UI_BOTTOM_TONE, UI_STATE_RX, 0 },
				{ "cannoli_disp_off_tone", UI_SIG_OFF, UI_BOTTOM_TONE, UI_STATE_IDLE, 0 },
				{ "cannoli_disp_off_ch", UI_SIG_OFF, UI_BOTTOM_CH, UI_STATE_RX, 0 },
				{ "cannoli_disp_off_off", UI_SIG_OFF, UI_BOTTOM_OFF, UI_STATE_IDLE, 0 },
				{ "cannoli_disp_needle_ch", UI_SIG_NEEDLE, UI_BOTTOM_CH, UI_STATE_IDLE, 0 },
				{ "cannoli_disp_bar_off", UI_SIG_BAR, UI_BOTTOM_OFF, UI_STATE_IDLE, 0 },
				{ "cannoli_disp_vfo_off", UI_SIG_OFF, UI_BOTTOM_TONE, UI_STATE_IDLE, 1 },
				{ "cannoli_disp_vfo_needle", UI_SIG_NEEDLE, UI_BOTTOM_TONE, UI_STATE_RX, 1 },
				{ "cannoli_disp_vfo_bar", UI_SIG_BAR, UI_BOTTOM_TONE, UI_STATE_RX, 1 },
			};
			UiMain_t base;
			unsigned px = 0;
			memset(&base, 0, sizeof base);
			side(&base.side[0], 14739000u, "", UI_TONE_CTCSS, "151.4");
			strcpy(base.side[0].name, "W6PIY");
			strcpy(base.side[0].bank, "LOCAL RPT");
			strcpy(base.side[0].tone_tx, "151.4");
			base.side[0].tone_mode = UI_TMODE_TONE;
			base.side[0].ch = 5; base.side[0].shift = 1; base.side[0].offset = 60000u;
			base.side[0].high_power = true; base.side[0].squelch = 2;
			base.single = true; base.battery = 3; base.bottom_color = COLOR_DIM;
			for (unsigned i = 0; i < sizeof D / sizeof D[0]; i++) {
				UiMain_t m = base;
				m.sig_style = D[i].style; m.bottom_mode = D[i].bottom;
				m.side[0].state = D[i].state;
				if (D[i].state == UI_STATE_RX) { m.side[0].sig = 60; m.side[0].sig_peak = 66; }
				if (D[i].vfo) { m.side[0].ch = 0; m.side[0].name[0] = 0; m.side[0].bank[0] = 0; m.side[0].freq = 14710500u; }
				UI_MainDraw(&m, true);
				snprintf(path, sizeof path, "%s/%s.ppm", dir, D[i].file);
				dump(path);
			}
			{
				UiMain_t seq[6];
				for (unsigned i = 0; i < 6; i++) { seq[i] = base; seq[i].sig_style = UI_SIG_OFF; seq[i].bottom_mode = UI_BOTTOM_TONE; }
				seq[1].side[0].state = UI_STATE_RX; seq[1].side[0].sig = 40;
				strcpy(seq[2].bottom, "DTMF 1");
				seq[2].side[0].state = UI_STATE_RX;
				seq[3].side[0].state = UI_STATE_TX;
				seq[4].side[0].ch = 6; strcpy(seq[4].side[0].name, "2M CALL"); seq[4].side[0].shift = 0; seq[4].side[0].freq = 14652000u;
				seq[5].bottom_mode = UI_BOTTOM_CH;   /* a new layout: drawn whole */
				UI_MainDraw(&seq[0], true);
				for (unsigned i = 1; i < 6; i++) {
					drawn = 0;
					UI_MainDraw(&seq[i], false);
					px += drawn;
					memcpy(part, fb, sizeof fb);
					UI_MainDraw(&seq[i], true);
					if (memcmp(part, fb, sizeof fb)) { printf("cannoli: display layout step %u differs from a full draw\n", i); bad++; }
				}
				printf("cannoli display layouts: %u pixels over 5 partial draws\n", px);
			}
		}
		{
			/* Cannoli: NAME SCROLL (Sal, 2026-12-30): "JOTA COMS 1" off (2x, cut at 10) and on (3x, from name_pos);
			 * then the steps drawn partly, each the same as a full draw, and what a step costs */
			static uint16_t part[LCD_HEIGHT][LCD_WIDTH];
			static const uint8_t POS[] = { 0, 2, 4 };
			UiMain_t n;
			unsigned px = 0, steps = 0;
			memset(&n, 0, sizeof n);
			side(&n.side[0], 14647500u, "", UI_TONE_CTCSS, "123.0");
			strcpy(n.side[0].name, "JOTA COMS 1");
			strcpy(n.side[0].bank, "JOTA");
			strcpy(n.side[0].tone_tx, "123.0"); strcpy(n.side[0].tone_rx, "123.0");
			n.side[0].tone_mode = UI_TMODE_TSQ;
			n.side[0].ch = 71; n.side[0].high_power = true; n.side[0].squelch = 2;
			n.single = true; n.battery = 3; n.bottom_color = COLOR_DIM; n.sig_style = UI_SIG_NEEDLE;
			UI_MainDraw(&n, true);
			snprintf(path, sizeof path, "%s/cannoli_scroll_off.ppm", dir);
			dump(path);
			n.side[0].name_scroll = true;
			for (unsigned i = 0; i < sizeof POS; i++) {
				n.side[0].name_pos = POS[i];
				UI_MainDraw(&n, true);
				snprintf(path, sizeof path, "%s/cannoli_scroll_%u.ppm", dir, POS[i]);
				dump(path);
			}
#if CANNOLI_NAME_CAROUSEL
			{
				/* Cannoli: carousel (Sal, 2026-12-30): "JOTA COMS 1" + 3 spaces is a ring of 14; through the wrap */
				static const uint8_t CPOS[] = { 0, 5, 8, 11 };   /* "JOTA CO", "COMS 1 ", "S 1   J", "   JOTA" */
				for (unsigned i = 0; i < sizeof CPOS; i++) {
					n.side[0].name_pos = CPOS[i];
					UI_MainDraw(&n, true);
					snprintf(path, sizeof path, "%s/cannoli_carousel_%02u.ppm", dir, CPOS[i]);
					dump(path);
				}
			}
			n.side[0].name_pos = 0;
			UI_MainDraw(&n, true);
			for (unsigned p2 = 1; p2 <= 11u + UI_NAME_GAP; p2++) {   /* round the whole ring, back to 0 */
				n.side[0].name_pos = (uint8_t)(p2 % (11u + UI_NAME_GAP));
#else
			n.side[0].name_pos = 0;
			UI_MainDraw(&n, true);
			for (unsigned p2 = 1; p2 <= 5; p2++) {     /* 5 is past the end: it shows the last 7 */
				n.side[0].name_pos = (uint8_t)(p2 % 6);
#endif
				drawn = 0;
				UI_MainDraw(&n, false);
				px += drawn; steps++;
				memcpy(part, fb, sizeof fb);
				UI_MainDraw(&n, true);
				if (memcmp(part, fb, sizeof fb)) { printf("cannoli: name scroll step %u differs from a full draw\n", p2); bad++; }
			}
			n.side[0].name_scroll = false;          /* turned off: back to 2x */
			drawn = 0;
			UI_MainDraw(&n, false);
			memcpy(part, fb, sizeof fb);
			UI_MainDraw(&n, true);
			if (memcmp(part, fb, sizeof fb)) { printf("cannoli: name scroll off differs from a full draw\n"); bad++; }
			printf("cannoli name scroll: %u pixels a step (%u steps)\n", steps ? px / steps : 0, steps);
#if CANNOLI_NAME_BROWSE
			{
				/* Cannoli: NAME BROWSE (Sal, 2026-12-30): while channels change, the whole name small (two 2x
				 * lines for 11-12 characters, in the bank row and the name row); settled, 3x and the carousel.
				 * Previews, then a browse -> settle -> scroll -> browse sequence, each partial draw == a full draw. */
				static const struct { const char *name; uint16_t ch; bool browse; bool scroll; uint8_t pos; const char *file; } B[] = {
					{ "JOTA COMS 1",  71, true,  true,  0, "cannoli_browse_jota" },
					{ "JOTA COMS 1",  71, false, true,  0, "cannoli_browse_settled" },
					{ "JOTA COMS 1",  71, false, true,  1, NULL },
					{ "2M SIMPLEX",   72, true,  true,  0, "cannoli_browse_10" },
					{ "NOAA 1",       73, true,  true,  0, "cannoli_browse_short" },
					{ "BAY AREA RPT", 74, true,  true,  0, "cannoli_browse_12" },
					{ "BAYAREARPTRS", 75, true,  true,  0, "cannoli_browse_nospace" },
					{ "BAYAREARPTRS", 75, false, true,  0, NULL },
					{ "JOTA COMS 1",  71, false, false, 0, "cannoli_browse_off" },   /* NAME SCROLL OFF: always whole */
					{ "2M SIMPLEX",   72, false, false, 0, NULL },
				};
				unsigned bpx = 0;
				n.side[0].name_scroll = true; n.side[0].name_browse = false; n.side[0].name_pos = 0;
				UI_MainDraw(&n, true);
				for (unsigned i = 0; i < sizeof B / sizeof B[0]; i++) {
					strcpy(n.side[0].name, B[i].name);
					n.side[0].ch = B[i].ch;
					n.side[0].name_browse = B[i].browse;
					n.side[0].name_scroll = B[i].scroll;
					n.side[0].name_pos = B[i].pos;
					drawn = 0;
					UI_MainDraw(&n, false);
					bpx += drawn;
					memcpy(part, fb, sizeof fb);
					UI_MainDraw(&n, true);
					if (memcmp(part, fb, sizeof fb)) { printf("cannoli: name browse step %u (%s) differs from a full draw\n", i, B[i].name); bad++; }
					if (B[i].file) {
						snprintf(path, sizeof path, "%s/%s.ppm", dir, B[i].file);
						dump(path);
					}
				}
				n.side[0].name_browse = false; n.side[0].name_scroll = true;
				strcpy(n.side[0].name, "JOTA COMS 1"); n.side[0].ch = 71;
				printf("cannoli name browse: %u pixels over %u partial draws\n", bpx, (unsigned)(sizeof B / sizeof B[0]));
			}
#endif
		}
		{
			/* Cannoli: VFO mode with the stacked meters: simplex idle, a repeater (SHIFT +) receiving, transmitting */
			static const struct { const char *file; uint32_t freq; int8_t shift; uint8_t state; uint8_t sig, peak, q; } V[] = {
				{ "cannoli_vfo_simplex", 14652000u, 0, UI_STATE_IDLE, 0, 0, 0 },
				{ "cannoli_vfo_rx", 14739000u, 1, UI_STATE_RX, 64, 72, 76 },
				{ "cannoli_vfo_tx", 14739000u, 1, UI_STATE_TX, 0, 0, 0 },
			};
			for (unsigned i = 0; i < sizeof V / sizeof V[0]; i++) {
				UiMain_t w;
				memset(&w, 0, sizeof w);
				side(&w.side[0], V[i].freq, "", V[i].shift ? UI_TONE_CTCSS : UI_TONE_NONE, V[i].shift ? "100.0" : "");
				if (V[i].shift) {
					strcpy(w.side[0].tone_tx, "100.0");
					w.side[0].tone_mode = UI_TMODE_TONE;
				}
				w.side[0].shift = V[i].shift; w.side[0].offset = V[i].shift ? 60000u : 0u;
				w.side[0].high_power = true; w.side[0].squelch = 2;
				w.side[0].state = V[i].state;
				w.side[0].sig = V[i].sig; w.side[0].sig_peak = V[i].peak; w.side[0].quality = V[i].q;
				w.single = true; w.battery = 3;
				w.bottom_color = COLOR_DIM;
				UI_MainDraw(&w, true);
				snprintf(path, sizeof path, "%s/%s.ppm", dir, V[i].file);
				dump(path);
			}
		}
	}
	{
		/* channel mode with names (DISPLAY: NAME), as app.c side_view fills it: the name large, number and frequency small */
		UiMain_t n;

		memset(&n, 0, sizeof n);
		side(&n.side[0], 14655000u, "005 146.550", UI_TONE_NONE, "");
		strcpy(n.side[0].big, "SIMPLEX");
		n.side[0].high_power = true;
		n.side[0].meter = 1;
		side(&n.side[1], 44200000u, "012 442.000", UI_TONE_CTCSS, "100.0");
		strcpy(n.side[1].big, "RPT 70CM");
		n.side[1].shift = 1;
		n.side[1].high_power = true;
		n.side[0].squelch = 3; n.side[1].squelch = 9; n.battery = 4;
		n.bottom_color = COLOR_DIM;
		UI_MainDraw(&n, true);
		snprintf(path, sizeof path, "%s/main_names.ppm", dir);
		dump(path);
		/* receiving on a named channel, the other side a long name on two lines */
		n.side[0].state = UI_STATE_RX;
		n.side[0].meter = 5;
		side(&n.side[1], 46256250u, "001 462.5625", UI_TONE_NONE, "");
		strcpy(n.side[1].big, "FAMILY CH 1");
		n.side[1].narrow = true;
		n.dual_watch = true;
		n.side[0].rx_only = true;            /* the crossed-out "TX" icon on the big line */
		n.side[1].tone_kind = UI_TONE_CTCSS;
		n.side[1].shift = -1;
		strcpy(n.side[1].tone, "254.1/D023N");   /* a long pair: the squelch is only its digit */
		n.side[1].squelch = 4;
		UI_MainDraw(&n, true);
		snprintf(path, sizeof path, "%s/main_names_rx.ppm", dir);
		dump(path);
		/* receive only on a frequency: all 9 large characters still fit beside the icon */
		side(&n.side[0], 44600625u, "VFO", UI_TONE_NONE, "");
		n.side[0].rx_only = true;
		UI_MainDraw(&n, false);
		snprintf(path, sizeof path, "%s/main_rxonly.ppm", dir);
		dump(path);
	}
	for (v.fkey = UI_F_NEWS; v.fkey <= UI_F_BT_WAITS; v.fkey++) {   /* the place on the left of the bar */
		UI_MainDraw(&v, false);
		snprintf(path, sizeof path, "%s/bar_%d.ppm", dir, v.fkey);
		dump(path);
	}
	v.fkey = UI_F_NONE;

	/* receiving on A, dual watch and lamp on, then B in channel mode with DCS and a shift */
	v.side[0].state = UI_STATE_RX;
	v.side[0].meter = 6;
	v.dual_watch = v.lamp = v.locked = v.scan = v.warning = true;
	v.fkey = UI_F_KEY;
	strcpy(v.battery_text, "100%");               /* MENU -> BATTERY: PERCENT; every status icon on */
	side(&v.side[1], 43950000u, "012 439.500", UI_TONE_DCS, "D023N");
	v.side[1].shift = -1;
	strcpy(v.side[1].big, "CITY RPTR 70");   /* too long for large: two small lines */
	strcpy(v.bottom, "DTMF 123*#");
	v.bottom_color = COLOR_WARN;
	UI_MainDraw(&v, false);
	snprintf(path, sizeof path, "%s/main_rx.ppm", dir);
	dump(path);

	/* transmitting: the microphone meter at the right end of the bottom line, at 0, 7 and 12 segments */
	{
		UiMain_t t = v;
		static const uint8_t lit[3] = { 0, 7, 12 };

		t.side[0].state = UI_STATE_TX;
		t.side[0].meter = 4;
		strcpy(t.bottom, "TX 0:42");
		t.bottom_color = COLOR_TX;
		for (int i = 0; i < 3; i++) {
			t.mic = (uint8_t)(1 + lit[i]);
			UI_MainDraw(&t, i == 0);
			snprintf(path, sizeof path, "%s/main_tx_mic%d.ppm", dir, i);
			dump(path);
		}
		t.mic = 0;
		UI_MainDraw(&t, false);   /* the meter goes when the transmission ends */
		snprintf(path, sizeof path, "%s/main_tx_mic_off.ppm", dir);
		dump(path);
		UI_MainDraw(&v, true);
	}

	/* B active, typing a frequency, scanning, low battery, airband AM on A */
	side(&v.side[0], 11850000u, "", UI_TONE_NONE, "");
	v.side[0].am = v.side[0].narrow = true;
	v.active = 1;
	strcpy(v.entry, "145.5--  ");
	v.scan = true;
	v.battery = 1;
	v.battery_low = true;
	v.warning = true;
	strcpy(v.bottom, "CHANNEL SAVED");
	v.bottom_color = COLOR_ACCENT;
	UI_MainDraw(&v, false);
	snprintf(path, sizeof path, "%s/main_entry.ppm", dir);
	dump(path);

	/* broadcast FM in the VFO (release 1.0.0): A on WFM at 101.1 MHz with its RDS name (a made-up station), playing */
	{
		UiMain_t w = v;
		side(&w.side[0], 10110000u, "WOPN-FM", UI_TONE_NONE, "");
		w.side[0].wfm = true;
		w.side[0].state = UI_STATE_RX;
		w.side[0].meter = 5;
		w.active = 0;
		w.entry[0] = 0;
		w.scan = w.battery_low = w.warning = false;
		w.battery = 3;
		w.bottom[0] = 0;
		UI_MainDraw(&w, true);
		snprintf(path, sizeof path, "%s/main_wfm.ppm", dir);
		dump(path);
		/* the time since the last reception on both sides, a countdown in the battery's place; by changes as whole */
		w = v;
		side(&w.side[0], 14652000u, "", UI_TONE_NONE, "");
		side(&w.side[1], 46256250u, "CH-003 OPEN", UI_TONE_CTCSS, "100.0");
		w.side[0].high_power = w.side[1].high_power = true;
		w.side[0].meter = 0;
		w.side[1].shift = 1;
		w.active = 0;
		w.entry[0] = 0;
		w.battery_low = false;
		UI_MainDraw(&w, false);
		strcpy(w.side[0].since, "42S");
		w.side[0].since_new = true;
		strcpy(w.side[1].since, "5M");
		strcpy(w.battery_text, "09:58");
		w.timer = COLOR_WARN;
		w.bottom[0] = 0;
		UI_MainDraw(&w, false);
		snprintf(path, sizeof path, "%s/main_since.ppm", dir);
		dump(path);
		{
			static uint16_t keep[LCD_HEIGHT][LCD_WIDTH];
			UiMain_t x = w;
			x.side[0].state = UI_STATE_RX;   /* heard again, then quiet with the time again */
			x.side[0].meter = 5;
			x.side[0].since[0] = 0;
			UI_MainDraw(&x, false);
			UI_MainDraw(&w, false);
			memcpy(keep, fb, sizeof fb);
			UI_MainDraw(&w, true);
			if (memcmp(keep, fb, sizeof fb)) {
				printf("FAIL: the time since a reception left something behind\n");
				return 1;
			}
		}
		UI_MainDraw(&v, true);           /* back to the scene the next checks expect */
	}

	/* the same scene drawn from scratch must look the same as the one drawn by changes */
	{
		static uint16_t keep[LCD_HEIGHT][LCD_WIDTH];
		memcpy(keep, fb, sizeof fb);
		memset(fb, 0xAA, sizeof fb);
		UI_MainDraw(&v, true);
		if (memcmp(keep, fb, sizeof fb)) {
			printf("FAIL: drawing only the changes left a different screen than a full redraw\n");
			return 1;
		}
	}
	/* the menu (src/ui/screen_menu.c): the first page (sections with their number ranges, ABOUT last), a section,
	 * a channel name being edited, and SYSTEM with the hidden items after a start with = held. Names and numbers
	 * as the app has them (ENABLE_KEYTEST on). */
	{
		static const char *const PAGE[] = { "APPS", "BLUETOOTH", "CHANNEL", "SCAN", "SYSTEM", "TRANSMIT", "ABOUT" };   /* Cannoli: A-Z */
		static const char *const PAGE_R[] = { "1-14", "15-21", "22-32", "33-40", "41-45", "46-59", 0 };
		static const char *const CH[] = { "SHIFT", "OFFSET", "TX POWER", "BANDWIDTH", "MODULATION", "STEP",
		                                  "SQUELCH" };
		static const char *const SYS[] = { "AUTO LOCK", "LOCK PTT", "MENU EXIT", "BUTTON MAP", "TASKS", "SLEEP NOW",
		                                   "KEY TEST", "REGION", "TX LOCK" };
		UiMenu_t m;
		memset(&m, 0, sizeof m);
		m.title = "MENU";
		m.count = 7;
		m.sel = 0;
		m.cursor = -1;
		for (int r = 0; r < UI_MENU_ROWS; r++) {   /* Cannoli: UI_MENU_ROWS (5 in the large menu), was 7 */
			m.name[r] = PAGE[r];
			m.right[r] = PAGE_R[r];
		}
		m.value = "14 ITEMS";
		UI_MenuDraw(&m, true);
		snprintf(path, sizeof path, "%s/menu.ppm", dir);
		dump(path);
		{                                           /* What a key costs the panel, in pixels. This is what drawing by
		                                             * changes saves, and the last case must write nothing at all. */
			static uint16_t keep[LCD_HEIGHT][LCD_WIDTH];
			unsigned page, row, corner;
			UiMenu_t w = m;                         /* the first page, as it is on screen now */

			drawn = 0;
			UI_MenuDraw(&w, true);
			page = drawn;
			w.sel = 1;                              /* UP or DOWN: two rows move, and the value with them */
			w.value = "21 ITEMS";
			drawn = 0;
			UI_MenuDraw(&w, false);
			row = drawn;
			strcpy(w.corner, "02/07");              /* a number typed in the corner: the corner alone */
			drawn = 0;
			UI_MenuDraw(&w, false);
			corner = drawn;
			memcpy(keep, fb, sizeof fb);
			drawn = 0;
			UI_MenuDraw(&w, false);                 /* nothing changed */
			if (drawn || memcmp(keep, fb, sizeof fb)) {
				printf("FAIL: a menu drawn again with nothing changed wrote %u pixels\n", drawn);
				return 1;
			}
			printf("menu redraw in pixels: the page %u, a row %u, the corner %u, nothing %u\n", page, row, corner, drawn);
			UI_MenuDraw(&m, true);                  /* back to the scene the next checks expect */
		}
		{                                           /* a page is drawn over the page before it: the result must be the same as
		                                             * drawing that page into a blank panel */
			static uint16_t keep[LCD_HEIGHT][LCD_WIDTH];
			UiMenu_t u = m;
			u.title = "SYSTEM";
			u.count = 9;
			u.sel = 1;
			u.value = "ON";
			for (int r = 0; r < UI_MENU_ROWS; r++) {
				u.name[r] = SYS[r];
				u.num[r] = (uint8_t)(46 + r);
				u.right[r] = 0;
			}
			UI_MenuDraw(&u, true);
			memcpy(keep, fb, sizeof fb);
			memset(fb, 0xAA, sizeof fb);
			UI_MenuDraw(&u, true);
			if (memcmp(keep, fb, sizeof fb)) {
				printf("FAIL: a menu page leaves something of the page before it\n");
				return 1;
			}
			/* One row scrolled off the top. The rows move up one and nothing is cleared first, so each row paints over
			 * the one it replaces. Drawn by changes, the panel must match that page drawn whole. */
			u.top = 1;
			u.sel = 4;
			for (int r = 0; r < UI_MENU_ROWS; r++)
				u.num[r] = (uint8_t)(47 + r);
			UI_MenuDraw(&u, true);                  /* the page the radio shows */
			u.top = 2;                              /* DOWN: one row on, and the selection with it */
			u.sel = 5;
			for (int r = 0; r < UI_MENU_ROWS; r++)
				u.num[r] = (uint8_t)(48 + r);
			UI_MenuDraw(&u, false);                 /* only what changed */
			memcpy(keep, fb, sizeof fb);
			memset(fb, 0xAA, sizeof fb);
			UI_MenuDraw(&u, true);
			if (memcmp(keep, fb, sizeof fb)) {
				printf("FAIL: a menu scrolled a row is not that page drawn whole\n");
				return 1;
			}

			/* A page with fewer rows than the page before it, as APPS with three apps after a page of seven. The rows
			 * it hasn't got get their background, or the rows of the page before show through. */
			UI_MenuDraw(&m, true);                  /* the page of seven, as the next page finds it */
			u = m;
			u.count = 3;
			u.sel = 1;
			u.top = 0;
			u.value = "3 ITEMS";
			for (int r = 0; r < UI_MENU_ROWS; r++) {
				u.name[r] = r < 3 ? PAGE[r] : 0;
				u.right[r] = r < 3 ? PAGE_R[r] : 0;
			}
			UI_MenuDraw(&u, true);                  /* a page change is drawn whole (app.c sets s_redraw) */
			memcpy(keep, fb, sizeof fb);
			memset(fb, 0xAA, sizeof fb);
			UI_MenuDraw(&u, true);
			if (memcmp(keep, fb, sizeof fb)) {
				printf("FAIL: a shorter menu page keeps rows of the page before it\n");
				return 1;
			}
			UI_MenuDraw(&m, true);
		}

		memset(&m, 0, sizeof m);                    /* an app's row: its version, then asked whether to delete it */
		m.title = "APPS";
		m.count = 4;
		m.sel = 2;
		m.cursor = -1;
		m.name[0] = "FM RADIO"; m.name[1] = "WEATHER"; m.name[2] = "SPECTRUM"; m.name[3] = "SNAKE";
		for (int r = 0; r < 4; r++)
			m.num[r] = (uint8_t)(30 + r);
		strcpy(m.corner, "32/58");
		m.value = "OPEN";
		m.note = "V1.0";
		UI_MenuDraw(&m, true);
		snprintf(path, sizeof path, "%s/menu_apps.ppm", dir);
		dump(path);
		{                                           /* DOWN moves to the next app: the value is the same word, OPEN, but the
		                                             * version under it is another, so the value line must be drawn again
		                                             * (2026-12-05) */
			static uint16_t keep[LCD_HEIGHT][LCD_WIDTH];
			UiMenu_t a = m;
			a.sel = 3;                              /* SNAKE */
			strcpy(a.corner, "33/58");
			a.note = "V1.3";
			UI_MenuDraw(&a, false);
			memcpy(keep, fb, sizeof fb);
			memset(fb, 0xAA, sizeof fb);
			UI_MenuDraw(&a, true);
			if (memcmp(keep, fb, sizeof fb)) {
				printf("FAIL: the menu's value line keeps the note of the row before it\n");
				return 1;
			}
			UI_MenuDraw(&m, true);                  /* back to the scene the next checks expect */
		}
		m.value = "DELETE?";
		m.note = "MENU YES   EXIT NO";
		m.warn = true;
		UI_MenuDraw(&m, false);
		snprintf(path, sizeof path, "%s/menu_delete.ppm", dir);
		dump(path);

		memset(&m, 0, sizeof m);
		m.title = "CHANNEL";
		m.count = 14;
		m.sel = 10;                                 /* SQUELCH, item 11 */
		m.top = UI_MenuTop(m.sel);
		m.cursor = -1;
		for (int r = 0; r < UI_MENU_ROWS; r++) {
			m.name[r] = CH[r];
			m.num[r] = (uint8_t)(m.top + r + 1);
		}
		strcpy(m.corner, "11/51");
		m.value = "3";
		UI_MenuDraw(&m, true);
		snprintf(path, sizeof path, "%s/menu_channel.ppm", dir);
		dump(path);

		m.sel = 1;                                  /* CH NAME, item 2, being edited */
		m.top = 0;
		{
			static const char *const TOP[] = { "FREQUENCY", "CH NAME", "RX TONE", "TX TONE", "SHIFT", "OFFSET",
			                                   "TX POWER" };
			for (int r = 0; r < UI_MENU_ROWS; r++) {
				m.name[r] = TOP[r];
				m.num[r] = (uint8_t)(r + 1);
			}
		}
		strcpy(m.corner, "ABC");             /* typing: letters (F: 123) */
		m.corner_warn = true;
		m.value = "CITY RPT";
		m.edit = true;
		m.cursor = 8;                                /* after the text: the next letter */
		UI_MenuDraw(&m, true);
		snprintf(path, sizeof path, "%s/menu_name.ppm", dir);
		dump(path);

		memset(&m, 0, sizeof m);
		m.title = "SYSTEM";
		m.count = 16;
		m.sel = 14;                                 /* REGION, item 52 */
		m.top = UI_MenuTop(m.sel);
		m.cursor = -1;
		for (int r = 0; r < UI_MENU_ROWS; r++) {
			m.name[r] = SYS[m.top + r - 7];
			m.num[r] = (uint8_t)(38 + m.top + r);
			m.hidden[r] = m.top + r >= 14;
		}
		strcpy(m.corner, "52/53");
		m.corner_warn = true;
		m.value = "US";
		m.edit = true;
		UI_MenuDraw(&m, true);
		snprintf(path, sizeof path, "%s/menu_hidden.ppm", dir);
		dump(path);
		{                                           /* a key draws only what changed, and that is the same screen */
			static uint16_t keep[LCD_HEIGHT][LCD_WIDTH];
			UiMenu_t n = m;
			UI_MenuDraw(&n, true);                  /* the page as it is, whole */
			n.sel = 12;                             /* the selection moved, its value with it */
			n.value = "OFF";
			UI_MenuDraw(&n, false);
			memcpy(keep, fb, sizeof fb);
			memset(fb, 0xAA, sizeof fb);
			UI_MenuDraw(&n, true);
			if (memcmp(keep, fb, sizeof fb)) {
				printf("FAIL: the menu's changes are not the same screen as the whole page\n");
				return 1;
			}
			UI_MenuDraw(&m, true);
		}
	}

	/* the apps (src/ui/screen_apps.c), with made-up readings */
	{
		/* spectrum: noise, a strong carrier left of centre, a weaker one right */
		UI_SpectrumFrame("12.5K 3.2MS", "-400K", "145.520", "+400K");
		for (int i = 0; i < UI_SPECTRUM_N; i++) {
			int h = 6 + (i * 7919) % 9;
			if (i >= 20 && i <= 22)
				h = i == 21 ? 70 : 38;
			if (i == 44)
				h = 30;
			UI_SpectrumBar((uint8_t)i, (uint8_t)h, i == 21);
		}
		UI_SpectrumPeak("PK 145.395 -76dBm", false);
		snprintf(path, sizeof path, "%s/app_spectrum.ppm", dir);
		dump(path);

		/* signal meter: a fox getting closer */
		static UiMeter_t m;
		memset(&m, 0, sizeof m);
		strcpy(m.left, "MR 012");
		strcpy(m.right, "FOX HUNT");
		m.dbm = -87;
		m.peak_dbm = -79;
		strcpy(m.sunits, "S9");
		m.hist_n = 90;
		for (int i = 0; i < m.hist_n; i++)
			m.hist[i] = (uint8_t)(8 + i * 30 / 90 + (i * 31) % 6);
		m.tick_sound = true;
		m.open = true;
		UI_MeterDraw(&m, true);
		snprintf(path, sizeof path, "%s/app_meter.ppm", dir);
		dump(path);

		/* system info */
		UiInfo_t p;
		memset(&p, 0, sizeof p);
		p.title = "SYSTEM INFO";
		p.label[0] = "BATTERY";  p.value[0] = "7.42V 63%";
		p.label[1] = "CALIB";    p.value[1] = "OK";
		p.label[2] = "FLASH";    p.value[2] = "OK";
		p.label[3] = "CHANNELS"; p.value[3] = "37 USED";
		p.label[4] = "TX LOCK";  p.value[4] = "HAM US";
		p.label[5] = "UPTIME";   p.value[5] = "1:23:45";
		p.label[6] = "VERSION";  p.value[6] = "1.0.18";
		p.label[7] = "BUILD";    p.value[7] = "81689c1";
		p.label[8] = "START";    p.value[8] = "NORMAL";
		p.hint = "ANY KEY: BACK";
		UI_InfoDraw(&p, true);
		snprintf(path, sizeof path, "%s/app_sysinfo.ppm", dir);
		dump(path);

		/* FM radio, with its diagnostic lines as they should read when it runs */
		static UiFm_t fm;
		memset(&fm, 0, sizeof fm);
		strcpy(fm.freq, "101.5");
		fm.stereo = true;
		fm.level = 72;
		fm.vol = 10;
		strcpy(fm.diag[0], "S9 CK0200/01C2 H10272");
		strcpy(fm.diag[1], "IRQ/S 1172 PK 9311");
		strcpy(fm.diag[2], "OUT/S 48000 DR 0 A0");
		strcpy(fm.bottom, "=SEEK A/B RDS * F+UP");
		gUiStatus.fkey = UI_F_KEY;
		UI_FmDraw(&fm, true);
		gUiStatus.fkey = UI_F_NONE;
		snprintf(path, sizeof path, "%s/app_fm.ppm", dir);
		dump(path);

		/* a call over an app's bar, answering it, and the app's own bar after it, changed meanwhile */
		{
			static uint16_t keep[LCD_HEIGHT][LCD_WIDTH];
			UI_StatusRefresh();
			strcpy(gUiStatus.call, "B: CITY RPTR 70");
			gUiStatus.call_bars = 5;
			UI_StatusRefresh();
			snprintf(path, sizeof path, "%s/app_call.ppm", dir);
			dump(path);
			UI_TitleRight("MONO", COLOR_WARN);
			strcpy(gUiStatus.call, "A: 462.5625");
			gUiStatus.call_tx = true;
			gUiStatus.call_bars = 7;
			UI_StatusRefresh();
			snprintf(path, sizeof path, "%s/app_call_tx.ppm", dir);
			dump(path);
			gUiStatus.call[0] = 0;
			gUiStatus.call_tx = false;
			UI_StatusRefresh();
			memcpy(keep, fb, sizeof fb);
			UI_TitleBar("FM RADIO", "");
			UI_TitleRight("MONO", COLOR_WARN);
			if (memcmp(keep, fb, sizeof fb)) {
				printf("FAIL: the bar after a call\n");
				return 1;
			}
			strcpy(gUiStatus.battery_text, "1:05");
			gUiStatus.timer = COLOR_INFO;
			UI_StatusRefresh();
			snprintf(path, sizeof path, "%s/app_timerbar.ppm", dir);
			dump(path);
			gUiStatus.battery_text[0] = 0;
			gUiStatus.timer = 0;
			UI_StatusRefresh();
		}

		/* FM radio in a normal build: no diagnostics, RDS station name and radio text instead */
		memset(fm.diag, 0, sizeof fm.diag);
		strcpy(fm.freq, "101.1");
		strcpy(fm.ps, "WOPN    ");
		strcpy(fm.rt, "NOW PLAYING: SOME SON");
		UI_FmDraw(&fm, true);
		snprintf(path, sizeof path, "%s/app_fm_rds.ppm", dir);
		dump(path);

		/* the RDS page (A/B), as the FM app fills it */
		static UiRds_t rp;
		static const char *const RL[UI_RDS_LINES] = {
			"PI 7B33 WOPN", "PS  WOPN", "PTY 10 COUNTRY", "PTYN COUNTRY!", "TP1 TA0 MUSIC DI 0001",
			"UTC 2026-11-27 07:45", "LOCAL 02:45 -5.0H", "AF 101.1 103.3", "NOW PLAYING: SOME SON",
			"G BY SOMEONE ON WOPN ", "101.1                ", "S P 453/0 0 2 4 A" };
		memset(&rp, 0, sizeof rp);
		strcpy(rp.right, "101.1");
		for (int i = 0; i < UI_RDS_LINES; i++)
			strcpy(rp.line[i], RL[i]);
		UI_RdsDraw(&rp, true);
		snprintf(path, sizeof path, "%s/app_rds.ppm", dir);
		dump(path);

		/* channel book, drawn with the menu screen */
		static const char *const CH[] = { "001 CALLING", "002 145.500", "005 CITY RPTR", "012 W1AW",
		                                  "013 GMRS 20", "020 MARINE 16", "021 NOAA 1" };
		UiMenu_t c;
		memset(&c, 0, sizeof c);
		c.title = "CHANNELS";
		c.count = 7;
		c.sel = 2;
		c.cursor = -1;
		for (int r = 0; r < UI_MENU_ROWS; r++)   /* Cannoli: was 7 */
			c.name[r] = CH[r];
		strcpy(c.corner, "CH 5");
		c.value = "146.94000";
		UI_MenuDraw(&c, true);
		snprintf(path, sizeof path, "%s/app_channels.ppm", dir);
		dump(path);

		/* snake */
		UI_GameFrame("SNAKE");
		UI_GameScore("SCORE 7");
		for (int i = 0; i < 9; i++)
			UI_GameCell((uint8_t)(6 + i), 9, i == 8 ? COLOR_ACCENT : COLOR_RX);
		for (int i = 0; i < 3; i++)
			UI_GameCell(5, (uint8_t)(9 - i), COLOR_RX);
		UI_GameCell(16, 4, COLOR_TX);
		snprintf(path, sizeof path, "%s/app_snake.ppm", dir);
		dump(path);

		/* WATERFALL, FREQ LIST, MARINE, TIMER and HAM REF are apps of UV-5R-Mini-Apps since 1.0.18 (commit 67eae4d took
		 * their sources out of this repo), so this preview has no scenes for them. */

		/* FREQ COPY, as app/fcopy.c lays it out, a radio caught */
		ST7735S_FillRect(0, 0, LCD_WIDTH, LCD_HEIGHT, COLOR_BG);
		UI_TitleBar("FREQ COPY", "");
		UI_PrintString("FREQ", 2, 14, COLOR_DIM, COLOR_BG, 1);
		UI_PrintString("TONE", 2, 46, COLOR_DIM, COLOR_BG, 1);
		UI_PrintString("146.52000 ", 2, 24, COLOR_ACCENT, COLOR_BG, 2);
		UI_PrintString("100.0HZ   ", 2, 56, COLOR_ACCENT, COLOR_BG, 2);
		UI_PrintString("SCAN CMP. ", 2, 80, COLOR_TEXT, COLOR_BG, 2);
		UI_PrintPadded("MENU SAVE  * AGAIN", 2, 118, COLOR_DIM, COLOR_BG, 21);
		snprintf(path, sizeof path, "%s/app_fcopy.ppm", dir);
		dump(path);

		/* MORSE, as app/morseapp.c lays it out: reading a CQ, then typing */
		for (int typing = 0; typing < 2; typing++) {
			static const char *const R[2][10] = {
				{ "HEARD  18 WPM", "", "CQ CQ CQ DE W1AW W1AW", "W1AW K", "SEND ON A 146.52000",
				  "CQ CQ DE N0CALL K", "SPEED 15 WPM (UP/DN)", "MENU TYPE A MESSAGE", "1 TRANSMIT IT",
				  "2 PLAY   3 PRACTICE" },
				{ "HEARD  18 WPM", "", "CQ CQ CQ DE W1AW W1AW", "W1AW K", "TYPE THE MESSAGE",
				  "CQ CQ DE N0C_     ABC", "2-9 LETTERS  0 SPACE", "SAME KEY: NEXT LETTER",
				  "* DELETE  # ABC/123", "MENU DONE" } };
			static const uint8_t Y[10] = { 13, 23, 33, 43, 66, 76, 86, 96, 106, 118 };
			ST7735S_FillRect(0, 0, LCD_WIDTH, LCD_HEIGHT, COLOR_BG);
			UI_TitleBar("MORSE", "");
			UI_TitleRight("RX", COLOR_RX);
			for (int r = 0; r < 10; r++)
				UI_PrintPadded(R[typing][r], 2, Y[r], r == 4 ? (typing ? COLOR_WARN : COLOR_ACCENT)
				               : (r >= 1 && r <= 3) || r == 5 ? COLOR_TEXT : typing && r == 9 ? COLOR_ACCENT
				               : COLOR_DIM, COLOR_BG, 21);
			UI_PrintPadded("CARRIER 172       KEY", 2, 53, COLOR_RX, COLOR_BG, 21);
			snprintf(path, sizeof path, "%s/app_morse%s.ppm", dir, typing ? "_type" : "");
			dump(path);
		}

		APP_WEATHER.enter();
		APP_WEATHER.tick(true);
		if (listening != 16247500u) {
			printf("WEATHER did not choose the strongest\n");
			bad++;
		}
		snprintf(path, sizeof path, "%s/app_weather.ppm", dir);
		dump(path);
		APP_WEATHER.key(KEY_ACT_DOWN);       /* WX2, then past the ends */
		if (listening != 16240000u || (APP_WEATHER.key(KEY_7), listening != 16252500u)
		    || (APP_WEATHER.key(KEY_ACT_UP), listening != 16255000u)) {
			printf("WEATHER keys\n");
			bad++;
		}
		APP_HEARD.enter();
		APP_HEARD.tick(true);
		APP_HEARD.key(KEY_ACT_DOWN);
		APP_HEARD.key(KEY_ACT_DOWN);
		snprintf(path, sizeof path, "%s/app_heard.ppm", dir);
		dump(path);
		if (APP_HEARD.key(KEY_ACT_MENU) != APPS_CHANNEL || gAppsChannel != 21 || (APP_HEARD.key(KEY_ACT_UP), APP_HEARD.key(KEY_ACT_MENU)) != APPS_TUNE
		    || gAppsTune != 14652000u || (APP_HEARD.key(KEY_0), APP_HEARD.key(KEY_ACT_MENU)) != APPS_STAY) {
			printf("HEARD keys\n");
			bad++;
		}

		/* the main screen reading Morse on the bottom line */
		{
			static UiMain_t m;
			memset(&m, 0, sizeof m);
			side(&m.side[0], 14405000u, "", UI_TONE_NONE, "");
			side(&m.side[1], 44600625u, "CH-003 PMR3", UI_TONE_CTCSS, "88.5");
			m.side[0].state = UI_STATE_RX;
			m.side[0].meter = 5;
			m.side[0].squelch = 3; m.side[1].squelch = 3; m.battery = 3;
			strcpy(m.bottom, "CW CQ DE W1AW K");
			m.bottom_color = COLOR_ACCENT;
			UI_MainDraw(&m, true);
			snprintf(path, sizeof path, "%s/main_cw.ppm", dir);
			dump(path);
		}
	}

	/* Scan panel: both sides/layouts, all display choices, 12-character names and 999/999.
	 * Every incremental transition must exactly match a clean render, including RX/hold/stop/typing. */
	{
		UiMain_t n = {0};
		static uint16_t keep[128][128];
		side(&n.side[0], 44287500u, "LOCAL", UI_TONE_CTCSS, "107.2");
		side(&n.side[1], 14652000u, "001 LOCAL", UI_TONE_NONE, "");
		strcpy(n.side[1].big, "SIMPLEX");
		n.battery = 3; n.bottom_color = COLOR_DIM;
		for (unsigned single = 0; single < 2; single++) for (unsigned active = 0; active < 2; active++) {
			n.single = single; n.active = active; n.scan = true; n.scan_hold = false;
			UiSide_t *a = &n.side[active];
			strcpy(a->label, "LOCAL"); a->state = UI_STATE_IDLE;
			for (unsigned mode = 0; mode < 3; mode++) {
				strcpy(a->big, mode == 1 ? "CH-211" : mode == 2 ? "" : "KJ7IY COLTON");
				n.scan_pos = 37; n.scan_total = 100;
				UI_MainDraw(&n, true);
				if (!single && !active) {
					const char *names[] = {"name", "number", "freq"};
					snprintf(path, sizeof path, "%s/scan_%s.ppm", dir, names[mode]); dump(path);
				}
				for (unsigned change = 0; change < 13; change++) {
					UiMain_t next = n; UiSide_t *b = &next.side[active];
					if (change == 0) strcpy(b->big, "NORTH COUNTY");
					if (change == 1) strcpy(b->big, "X");
					if (change == 2) next.scan_pos = next.scan_total = 999;
					if (change == 3) next.scan_pos = next.scan_total = 1;
					if (change == 4) next.scan_pos = next.scan_total = 0;
					if (change == 5) {b->state = UI_STATE_RX; b->meter = 5;}
					if (change == 6) next.scan_hold = true;
					if (change == 7) next.scan = false;
					if (change == 8) b->state = UI_STATE_TX;
					if (change == 9) strcpy(next.entry, "146.52000");
					if (change == 10) next.active ^= 1;
					if (change == 11) next.single = !single;
					if (change == 12) strcpy(b->label, "ABCDEFGHIJKL");
					UI_MainDraw(&n, true); UI_MainDraw(&next, false); memcpy(keep, fb, sizeof fb);
					UI_MainDraw(&next, true);
					if (change == 2 && !single) { /* verify the rendered digits, not just incremental/full agreement
					                               * (Cannoli: the single view scans in the large view, no counter) */
						unsigned cy = single ? 92 : 52 + active * 51;
						UI_PrintString("999/999", 84, cy, COLOR_INFO, COLOR_BG, 1);

					}
					if (memcmp(keep, fb, sizeof fb)) {printf("scan transition %u mode %u single %u active %u\n", change, mode, single, active);bad++;}
					UI_MainDraw(&n, false); memcpy(keep, fb, sizeof fb); UI_MainDraw(&n, true);
					if (memcmp(keep, fb, sizeof fb)) {printf("scan return %u mode %u single %u active %u\n", change, mode, single, active);bad++;}
					if (!active && mode == 0 && change == 0) {
						UI_MainDraw(&next, true); snprintf(path, sizeof path, "%s/scan_%s.ppm", dir, single ? "single" : "long_name"); dump(path);
					}
					if (!single && !active && mode == 0 && change == 5) {
						UI_MainDraw(&next, true); snprintf(path, sizeof path, "%s/scan_receiving.ppm", dir); dump(path);
					}
				}
				UI_MainDraw(&n, true); drawn = 0; UI_MainDraw(&n, false);
				if (drawn) {printf("unchanged scan redrew %u pixels\n", drawn);bad++;}
			}
		}
	}	if (bad) {
		printf("FAIL: %u pixels or windows off the screen\n", bad);
		return 1;
	}
	printf("ui_preview: all passed\n");
	return 0;
}
