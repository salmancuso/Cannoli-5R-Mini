/* Cannoli 5R Mini: the built-in lists (WEATHER, MARINE, RAILROAD, AIR), read-only banks stored in the firmware and
 * shown after the user's banks in the bank picker (docs/BUILT-IN-LISTS.md). Every channel is receive only; its note
 * takes the tone row. */
#ifndef APP_LISTS_H
#define APP_LISTS_H

#include <stdint.h>

#define LISTS_COUNT 4u
enum { LIST_AM = 1, LIST_NARROW = 2, LIST_WARN = 4 /* the note in yellow: an emergency channel */ };

typedef struct {
	uint32_t freq;                       /* 10 Hz */
	char     name[9];                    /* "CH 16", "WX 1", "CH 020": 7 characters fit 3x; MULTICOM (8) shows 2x */
	char     note[11];                   /* "DISTRESS": 10 characters at most (2x) */
	uint8_t  flags;                      /* LIST_* */
} ListCh_t;

const char     *LISTS_Name(unsigned list);              /* "WEATHER"; "" past the end */
unsigned        LISTS_Size(unsigned list);              /* its channels */
const ListCh_t *LISTS_Get(unsigned list, unsigned i);   /* 0 past the end */

#endif
