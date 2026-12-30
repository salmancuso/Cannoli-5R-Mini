/* Cannoli 5R Mini: the bank picker (layout in ui/screen_banks.h). */
#include "ui/screen_banks.h"
#include "driver/st7735s.h"
#include "ui/helper.h"
#include "ui/status.h"
#include "ui/theme.h"

#define BANKS_Y     13u                  /* the first row */
#define BANKS_ROW_H 16u
#define BANKS_TEXT_X 6u                  /* after the green mark: 10 characters at 2x */
#define BANKS_CHARS 10u

static UiBanks_t s_drawn;

uint8_t UI_BanksTop(uint8_t sel, uint8_t top)
{
	if (sel < top)
		return sel;
	if (sel >= top + UI_BANKS_ROWS)
		return (uint8_t)(sel - UI_BANKS_ROWS + 1u);
	return top;
}

static void row_draw(const UiBanks_t *b, unsigned r)
{
	unsigned row = b->top + r;
	uint8_t y = (uint8_t)(BANKS_Y + BANKS_ROW_H * r);
	bool sel = row == b->sel;
	uint16_t bg = sel ? COLOR_ACCENT : COLOR_BG;
	char name[13];
	unsigned i;

	ST7735S_FillRect(0, y, LCD_WIDTH, BANKS_ROW_H, bg);
	if (row >= b->rows)
		return;
	b->name(row, name);
	name[12] = 0;
	for (i = 0; i < BANKS_CHARS && name[i]; i++)
		;
	name[i] = 0;                         /* cut to what fits */
	if (row == b->current)
		ST7735S_FillRect(0, (uint8_t)(y + 2u), 3, 12, COLOR_RX);
	UI_PrintString(name, BANKS_TEXT_X, (uint8_t)(y + 1u),
	               b->builtin && row >= b->builtin && !sel ? COLOR_INFO : COLOR_TEXT, bg, 2);   /* built-in lists blue */
}

void UI_BanksDraw(const UiBanks_t *b, bool full)
{
	bool rows = full || b->top != s_drawn.top || b->rows != s_drawn.rows || b->current != s_drawn.current
	            || b->name != s_drawn.name || b->builtin != s_drawn.builtin;

	if (full) {
		UI_TitleBar("BANKS", b->right);
		UI_TitleRight(b->right, COLOR_INFO);   /* the count in blue, as the bank line */
		ST7735S_FillRect(0, (uint8_t)UI_BAR_H, LCD_WIDTH, (uint8_t)(BANKS_Y - UI_BAR_H), COLOR_BG);
		ST7735S_FillRect(0, (uint8_t)(BANKS_Y + BANKS_ROW_H * UI_BANKS_ROWS), LCD_WIDTH,
		                 (uint8_t)(LCD_HEIGHT - BANKS_Y - BANKS_ROW_H * UI_BANKS_ROWS), COLOR_BG);
	} else {
		unsigned i = 0;
		while (i < sizeof b->right && b->right[i] == s_drawn.right[i] && b->right[i])
			i++;
		if (i < sizeof b->right && b->right[i] != s_drawn.right[i])
			UI_TitleRight(b->right, COLOR_INFO);
	}
	for (unsigned r = 0; r < UI_BANKS_ROWS; r++) {
		unsigned row = b->top + r;
		if (rows || row == b->sel || row == s_drawn.sel)
			row_draw(b, r);
	}
	s_drawn = *b;
}
