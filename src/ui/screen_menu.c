/* Open-UV5R-Mini: the menu screen. See ui/screen_menu.h. */
#include "ui/screen_menu.h"
#include "driver/st7735s.h"
#include "ui/helper.h"
#include "ui/theme.h"
#include "ui/status.h"

/* Where the parts of the panel are. ui/screen_menu.h has the layout itself.
 * The screen is not cleared before it is drawn, so between them these parts have to cover every row of the panel.
 * tests/ui_preview.c checks that. */
#ifndef CANNOLI_MENU_RANGES
#define CANNOLI_MENU_RANGES 0              /* Cannoli: no "1-14" at the right of the first page; the value says "14 ITEMS" */
#endif
#if CANNOLI_BIG_MENU
/* Cannoli: rows of 16 pixels with no gaps (y 13-92), the text 2x one pixel down; one blank line, the rule at 94 */
#define MENU_ROW_Y(r)  (15 + 16 * (r))     /* the y of row r's text, so its background starts at y - 2 as upstream's */
#define MENU_ROW_H     16
#define MENU_RULE_Y    94
#define MENU_VALUE_Y   95
#define MENU_VALUE_H   33
#else
#define MENU_ROW_Y(r)  (15 + 12 * (r))     /* the y of row r's text */
#define MENU_ROW_H     11                  /* a row's background: 2 rows above its text and 1 below */
#define MENU_GAP_Y(r)  (MENU_ROW_Y(r) + 9) /* the 1-pixel gap under row r: 24, 36, ... */
#define MENU_RULE_Y    98                  /* the line under the list */
#define MENU_VALUE_Y   99                  /* the value, with the note's line under it */
#define MENU_VALUE_H   29                  /* down to the bottom of the panel */
#endif

static unsigned text_len(const char *s)
{
	unsigned n = 0;
	while (s && s[n])
		n++;
	return n;
}

/* A 32-bit hash of a text, to tell whether what the app asks for is still what was drawn. hash_add goes on from a hash
 * already begun, which is how two texts are made into one hash.
 * The texts are not kept: .bss is full (the RAM region is 0x14000..0x22000), and the app's own buffer (draw_menu's
 * char b[14]) is overwritten by the next call anyway (2026-12-05). */
static uint32_t hash_add(uint32_t h, const char *s)
{
	for (; s && *s; s++)
		h = h * 31u + (uint8_t)*s;
	return h;
}

static uint32_t hash(const char *s) { return hash_add(0u, s); }

/* What was drawn last time. The rows of a page are the section's items starting at top, so the list is drawn again when
 * top moves or the highlight moves. The corner and the value line are drawn again when their text or colour changes. */
static struct {
	bool     ok;                           /* something has been drawn, so there is something to compare with */
	uint32_t value, corner;                /* hash of the value line (the value and its note), hash of the corner */
	uint8_t  top, sel, flags;
	int8_t   cursor;
} s_menu_drawn;
enum { F_WARN = 1, F_EDIT = 2, F_CORNER_WARN = 4 };   /* m->warn, m->edit, m->corner_warn */
#define F_VALUE (F_WARN | F_EDIT)         /* the flags that decide the colour of the value line */

uint8_t UI_MenuTop(uint8_t sel)
{
	return sel < UI_MENU_ROWS ? 0 : (uint8_t)(sel - UI_MENU_ROWS + 1);
}

void UI_MenuDraw(const UiMenu_t *m, bool full)
{
	const char *title = m->title ? m->title : "MENU", *value = m->value ? m->value : "", *note = m->note ? m->note : "";
	uint8_t flags = (uint8_t)((m->warn ? F_WARN : 0u) | (m->edit ? F_EDIT : 0u) | (m->corner_warn ? F_CORNER_WARN : 0u));
	/* The value line is one part of the panel: the value, and the note under it, so both are hashed together. On the
	 * APPS page every row's value is the word OPEN and the note is that app's version, so the selection can move while
	 * the value stays the same (2026-12-05). */
	uint32_t vhash = hash_add(hash(value), note), chash = hash(m->corner);
	bool all, value_again, corner_again;
	char n[4];

	all = full || !s_menu_drawn.ok;        /* nothing has been drawn yet: draw everything */
	value_again = all || vhash != s_menu_drawn.value || (flags & F_VALUE) != (s_menu_drawn.flags & F_VALUE)
	              || m->cursor != s_menu_drawn.cursor;
	corner_again = all || chash != s_menu_drawn.corner
	               || (flags & F_CORNER_WARN) != (s_menu_drawn.flags & F_CORNER_WARN);

	if (all) {
		/* The screen is not cleared first: the bar, the seven rows with their gaps, the rule and the value area between
		 * them cover every row of the panel (0-10 the bar, 11-12 under it, 13-95 the rows and their gaps, 96-97 above
		 * the rule, 99-127 the value), so a new page is drawn over the old one. Clearing first made the screen flicker
		 * (2026-12-05). */
		UI_TitleBar(title, 0);
		ST7735S_FillRect(0, (uint8_t)UI_BAR_H, 128, 2, COLOR_BG);            /* under the bar */
#if CANNOLI_BIG_MENU
		ST7735S_FillRect(0, (uint8_t)(MENU_RULE_Y - 1), 128, 1, COLOR_BG);   /* Cannoli: the line above the rule */
#else
		for (int r = 0; r < UI_MENU_ROWS - 1; r++)              /* the gap under each row except the last */
			ST7735S_FillRect(0, (uint8_t)MENU_GAP_Y(r), 128, 1, COLOR_BG);
		ST7735S_FillRect(0, (uint8_t)(MENU_RULE_Y - 2), 128, 2, COLOR_BG);   /* above the rule */
#endif
		ST7735S_FillRect(0, (uint8_t)MENU_RULE_Y, 128, 1, COLOR_DIM);
	}
	if (corner_again)
		UI_TitleRight(m->corner, m->corner_warn ? COLOR_WARN : COLOR_DIM);

	if (all || m->top != s_menu_drawn.top || m->sel != s_menu_drawn.sel) {
		for (int r = 0; r < UI_MENU_ROWS; r++) {
			uint8_t y = (uint8_t)MENU_ROW_Y(r);
			bool sel = m->top + r == m->sel;
			uint16_t bg = sel ? COLOR_ACCENT : COLOR_BG;

			if (!all && m->top == s_menu_drawn.top && !sel && s_menu_drawn.top + r != s_menu_drawn.sel)
				continue;                  /* not a row that changed: neither the one selected now nor the one before */
			ST7735S_FillRect(0, (uint8_t)(y - 2), 128, MENU_ROW_H, bg);
			if (m->top + r >= m->count)
				continue;                  /* past the last item: only its background, so the rows of a longer page before it are cleared */
#if CANNOLI_BIG_MENU
			{                              /* Cannoli: the name 2x (10 characters), no number; the right text small
			                                * where it fits after the name; a hidden item's name in yellow */
				const char *nm = m->name[r] ? m->name[r] : "";
				char cut[11];
				unsigned i = 0, rw = text_len(m->right[r]);
				for (; i < 10u && nm[i]; i++)
					cut[i] = nm[i];
				cut[i] = 0;
				/* the 2x cell is 16 pixels with its background: exactly the row, from its top (y - 2) */
				UI_PrintString(cut, 4, (uint8_t)(y - 2), !sel && m->hidden[r] ? COLOR_WARN : COLOR_TEXT, bg, 2);
				if (CANNOLI_MENU_RANGES && rw && 4u + 12u * i + 6u + 6u * rw <= 125u)   /* off (Sal, 2026-12-30) */
					UI_PrintString(m->right[r], (uint8_t)(125 - 6 * rw), (uint8_t)(y + 3),
					               sel ? COLOR_TEXT : COLOR_DIM, bg, 1);
				continue;
			}
#endif
			if (m->num[r])
				UI_PrintString(UI_FormatDec(n, m->num[r], 2), 3, y,
				               sel ? COLOR_TEXT : m->hidden[r] ? COLOR_WARN : COLOR_DIM, bg, 1);
			UI_PrintString(m->name[r] ? m->name[r] : "", m->num[r] ? 22 : 6, y, COLOR_TEXT, bg, 1);   /* no number: from the left */
			if (m->right[r])
				UI_PrintString(m->right[r], (uint8_t)(125 - 6 * text_len(m->right[r])), y,
				               sel ? COLOR_TEXT : COLOR_DIM, bg, 1);
		}
	}

	/* The value of the selected row, large if it fits, and the note under it */
	if (value_again) {
		unsigned len = text_len(value);
		uint16_t fg = m->warn ? COLOR_TX : m->edit ? COLOR_RX : COLOR_WARN;
		uint8_t up = *note ? 5 : 0;

		ST7735S_FillRect(0, (uint8_t)MENU_VALUE_Y, 128, MENU_VALUE_H, COLOR_BG);   /* everything below the rule */
#if CANNOLI_BIG_MENU
		up = *note ? 7 : 0;                /* Cannoli: the value higher in the taller area when a note is under it */
#endif
		if (len <= 10) {
			uint8_t x = (uint8_t)((128 - 12 * len) / 2);
			UI_PrintString(value, x, (uint8_t)(CANNOLI_BIG_MENU ? 104 - up : 107 - up), fg, COLOR_BG, 2);
			if (m->cursor >= 0)
				ST7735S_FillRect((uint8_t)(x + 12 * m->cursor), (uint8_t)(CANNOLI_BIG_MENU ? 120 - up : 123), 10, 2, COLOR_TEXT);
		} else {
			uint8_t x = (uint8_t)(len < 21 ? (128 - 6 * len) / 2 : 0);
			UI_PrintString(value, x, (uint8_t)(CANNOLI_BIG_MENU ? 108 - up : 110 - up), fg, COLOR_BG, 1);
			if (m->cursor >= 0)
				ST7735S_FillRect((uint8_t)(x + 6 * m->cursor), (uint8_t)(CANNOLI_BIG_MENU ? 117 - up : 119), 5, 1, COLOR_TEXT);
		}
		if (up) {
			len = text_len(note);
			UI_PrintString(note, (uint8_t)(len < 21 ? (128 - 6 * len) / 2 : 0), 119, COLOR_DIM, COLOR_BG, 1);
		}
	}

	s_menu_drawn.ok = true;
	s_menu_drawn.value = vhash;
	s_menu_drawn.corner = chash;
	s_menu_drawn.top = m->top;
	s_menu_drawn.sel = m->sel;
	s_menu_drawn.flags = flags;
	s_menu_drawn.cursor = m->cursor;
}
