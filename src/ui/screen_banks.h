/* Cannoli 5R Mini: the bank picker (hold A/B in single view; docs/CANNOLI-KEYS-MENUS.md D1, screen guide v2 page 20).
 *
 *   y 0-10    title bar: "BANKS", the highlighted bank's channel count ("57 CH"), battery
 *   y 13-124  7 rows, 2x, 16 pixels each: ALL first, then the banks. The highlighted row is filled blue; the bank in
 *             use has a green mark at the left edge.
 *
 * Data-driven like ui/screen_main.c, so tests/ui_preview.py can draw it on the PC. The names come through a callback
 * so the list itself never sits in RAM. */
#ifndef UI_SCREEN_BANKS_H
#define UI_SCREEN_BANKS_H

#include <stdbool.h>
#include <stdint.h>

#define UI_BANKS_ROWS 7u

typedef struct {
	uint8_t rows;                         /* 1 + the number of banks: row 0 is ALL */
	uint8_t sel;                          /* the highlighted row */
	uint8_t top;                          /* the first row on the screen (UI_BanksTop) */
	uint8_t current;                      /* the row in use */
	char    right[8];                     /* the title bar's right text: the highlighted row's count */
	uint8_t builtin;                      /* Cannoli: the first built-in list's row (shown blue); 0 = none */
	void  (*name)(unsigned row, char out[13]);
} UiBanks_t;

/* The first row to show so that sel is on the screen, moving as little as possible from top. */
uint8_t UI_BanksTop(uint8_t sel, uint8_t top);
/* full: the whole screen; else only what changed since the last call. */
void UI_BanksDraw(const UiBanks_t *b, bool full);

#endif
