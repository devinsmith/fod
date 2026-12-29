/*
 * Fountain of Dreams - Reverse Engineering Project
 *
 * Copyright (c) 2026 Devin Smith <devin@devinsmith.net>
 *
 * Permission to use, copy, modify, and distribute this software for any
 * purpose with or without fee is hereby granted, provided that the above
 * copyright notice and this permission notice appear in all copies.
 *
 * THE SOFTWARE IS PROVIDED "AS IS" AND THE AUTHOR DISCLAIMS ALL WARRANTIES
 * WITH REGARD TO THIS SOFTWARE INCLUDING ALL IMPLIED WARRANTIES OF
 * MERCHANTABILITY AND FITNESS. IN NO EVENT SHALL THE AUTHOR BE LIABLE FOR
 * ANY SPECIAL, DIRECT, INDIRECT, OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
 * WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS, WHETHER IN AN
 * ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION, ARISING OUT OF
 * OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THIS SOFTWARE.
 */

#include <stddef.h>

#include "game.h"
#include "level.h"
#include "npc.h"

// Base pointer to NPC data that represents the raw
// bytes of all the NPCs in the current level.
// KEH: DSEG:D206
unsigned char *npc_base = NULL;

// KEH: DSEG:D1DE
unsigned char *ptr_D1DE = NULL;

// KEH: DSEG:0xCDB0
// This is a variable that keeps track of up to 3 names of NPC
// characters. It's usually only populated with 1 name, but in the case
// of a battle it might have up to 3 names populated.
const char *npc_names[3];

struct step {
    int16_t dx;
    int16_t dy;
};

// KEH: DSEG:0x0170. 8 directions x 3 choices: preferred step, then two fallbacks.
// -y is north. Indexed by step_direction() + try (0..2).
static const struct step step_table[24] = {
    /*  0  N  */ {  0, -1 }, {  1, -1 }, { -1, -1 },
    /*  3  S  */ {  0,  1 }, { -1,  1 }, {  1,  1 },
    /*  6  E  */ {  1,  0 }, {  1,  1 }, {  1, -1 },
    /*  9  SE */ {  1,  1 }, {  0,  1 }, {  1,  0 },
    /* 12  NE */ {  1, -1 }, {  1,  0 }, {  0, -1 },
    /* 15  W  */ { -1,  0 }, { -1, -1 }, { -1,  1 },
    /* 18  SW */ { -1,  1 }, {  0,  1 }, { -1,  0 },
    /* 21  NW */ { -1, -1 }, {  0, -1 }, { -1,  0 },
};

// KEH: seg000:0x0C62
void npc_move(int8_t *npc_x, int8_t *npc_y, int8_t x, int8_t y)
{
  int16_t dir = step_direction(x, y, 1);                /* var_2 */

  for (int tries = 0; tries < 3; tries++, dir++) { /* var_4 */
    const int16_t nx = x + step_table[dir].dx;
    const int16_t ny = y + step_table[dir].dy;

    if (is_walkable(nx, ny) && !is_party_at(nx, ny)) {
      *npc_x = (int8_t)nx;
      *npc_y = (int8_t)ny;
      sub_7E09();
      return;
    }
  }
  /* All three blocked: the monster stays where it is. */
}
