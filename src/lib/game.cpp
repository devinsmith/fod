/*
 * Fountain of Dreams - Reverse Engineering Project
 *
 * Copyright (c) 2018-2026 Devin Smith <devin@devinsmith.net>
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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "ui.h"

// KEH: DSEG:0x00EE
static uint32_t g_save_count = 0;

// KEH DSEG:0xBEE8
uint16_t word_BEE8 = 0;

// KEH DSEG:0x1EC04
uint32_t dword_1EC04 = 0;

struct game_state g_game_state;

// KEH: DSEG:0x1A36
static uint16_t party_sprite_positions[2][4] = {
  { 0x1E70, 0x1E68, 0x1E78, 0x1E80 }, // Set 0
  { 0x1E90, 0x1E88, 0x1E98, 0x1EA0 }  // Set 1
};

// KEH: DSEG:0x1A48
int current_direction = 0;

// KEH: DSEG:0x1A4A
const char *current_player_name;

// seg000:0x0105
// Returns true if this is a saved game
// Returns false if this ia a new game.
bool load_game_state()
{
  FILE *fp = fopen("disk1", "rb");
  if (fp == NULL) {
    fprintf(stderr, "Couldn't read disk1, exiting!\n");
    exit(1);
  }

  struct game_state tmp;
  size_t n = fread(&tmp, 1, sizeof(tmp), fp);
  fclose(fp);

  // Make sure we read a full struct of data.
  if (n == sizeof(tmp) && tmp.save_count != 0) {
    g_game_state = tmp;
    // Populate global variables.
    // Part of keh.exe (sub_1BE)
    g_save_count++;
    return true;
  }

  memset(&g_game_state, 0, sizeof(g_game_state));
  struct game_state *g = &g_game_state;

  // Initialize players
  for (int i = 0; i < 5; i++) {
    struct player_rec *p = &g->players[i];

    g->party_order[i] = i;

    p->name[0] = '\0';
    p->inventory_count = 6;
    p->rank = 1;
    p->gender = 1;

    // Initialize items array
    for (int n = 0; n < 32; n++) {
      p->items[n].item_id = 0xFF;
      p->items[n].ammo_type = 0;
      p->items[n].ammo_count = 0;
      p->items[n].props[0] = 0;
    }

    // 0x01DF
    p->items[0].item_id = 2; // .22 Handgun
    p->items[0].ammo_count = 9;  // starting weapon with 9 rounds of ammo.
    p->items[1].item_id = 0x0C; // .22 Clip
    p->items[2].item_id = 0x0C; // .22 Clip
    p->items[3].item_id = 0x20; // Machete
    p->items[4].item_id = 0x29; // Leather Vest
    p->items[5].item_id = 0x37; // Canteen

    p->equipped_weapon = 0xFF; // Nothing equipped.
    p->equipped_armor[0] = p->equipped_armor[1] = p->equipped_armor[2] = 0xFF;

    p->unknown_4F = 0; // ?
    p->pending_mutation = 0;
    p->mutations = 0;
    p->mutation_free_until_day = 0;
    p->mutation_free_until_hour = 0;
    p->unknown_57 = 0;
    p->unknown_49 = 0;

    p->unknown_5A = 0;
    p->unknown_5C = 0;
    p->unknown_5E = 0x5DC; // 1500
    p->unknown_60 = 0;

    g->unknown_flags_table[250 + i] = 0;
  }

  // 0x298
  g->unknown_7 = 0;
  g->hour = 9;  // 9 am
  g->minute = 0;
  g->x_pos = 10;
  g->y_pos = 6;
  g->money = 100;
  g->day_of_week = 1;
  g->in_water = 0;
  g->map_depth = 0;
  g->map_stack[0] = 0x1C;
  g->map_x[0] = 10; // x_pos
  g->map_y[0] = 6; // y_pos
  g->party_size = 0; // Number of players in the party
  g->unknown_7B6 = 0;

  return false; // new game
}

/* Save game state to disk1 */
// KEH: seg000:0x8827
bool save_game_state()
{
  struct game_state *g = &g_game_state;

  g->save_count = g_save_count++;

  FILE *fp = fopen("disk1", "wb");
  if (fp == NULL) {
    fprintf(stderr, "Error: Could not open file 'disk1' for writing\n");
    return false;
  }

  // The original game wrote directly from a struct to a file, but this is not
  // endian safe, and it also seems that there might be padding bytes that are
  // saved and read as well.
  size_t n = fwrite(&g_game_state, 1, sizeof(struct game_state), fp);
  if (n != sizeof(struct game_state)) {
    fclose(fp);
    fprintf(stderr, "Error: Could not write game state to 'disk1'\n");
    return false;
  }

  if (fclose(fp) != 0) {
    fprintf(stderr, "Error: Could not close 'disk1'\n");
    return false;
  }

  return true;
}

// FOD: seg000:0x03E0
void save_initial_game_state()
{
  struct game_state *g = &g_game_state;

  g->save_count = 1;

  for (int i = 0; i < g_game_state.party_size; i++) {
    g->players[i].unknown_49 = (i - 6);
    g->unknown_flags_table[(uint8_t)(i - 6)] = 1;
  }

  save_game_state();
}

// KEH: seg000:0x073E
// Returns true if (xpos, ypos) is within 'radius' of the player on
// both axes (an axis-aligned square centered on the player, edges inclusive).
// See also Chebyshev distance.
bool is_near_player(int radius, int xpos, int ypos)
{
  int dx = xpos - g_game_state.x_pos;
  int dy = ypos - g_game_state.y_pos;

  return abs(dx) <= radius && abs(dy) <= radius;
}

// KEH: seg000:0x0795
// Returns smallest radius (1..63) at which (x, y) counts as near the player, otherwise 64
int distance_to_player(int x, int y)
{
  int dist;

  for (dist = 1; dist < 64; dist++) {
    if (is_near_player(dist, x, y))
      break;
  }

  return dist;
}

#define SIGN_OF_DIFF(a, b) (((a) > (b)) - ((a) < (b)))   /* -1, 0 or 1 */

/* Returns the start of a 3-entry group in step_table. */
int16_t step_direction(int8_t x, int8_t y, bool toward)
{
  static const uint8_t group[3][3] = {
    /*            west  same  east */
    /* north */ {  21,    0,   12 },
    /* same  */ {  15,    3,    6 },
    /* south */ {  18,    3,    9 },
  };

  // Player position (px, py)
  const int8_t px = (int8_t)g_game_state.x_pos;
  const int8_t py = (int8_t)g_game_state.y_pos;

  const int8_t from_x = toward ? x  : px;
  const int8_t from_y = toward ? y  : py;
  const int8_t to_x   = toward ? px : x;
  const int8_t to_y   = toward ? py : y;

  return group[SIGN_OF_DIFF(to_y, from_y) + 1]
              [SIGN_OF_DIFF(to_x, from_x) + 1];
}

// KEH: seg000:0xDFC6
// Saves the player's current direction, as well as updating the sprite
// character to reflect the direction accurately.
void set_direction(int direction)
{
  if (direction != 5) {
    current_direction = direction;

    // The direction set consulted a variable in KEH: DSEG:0x1A46
    // which was copied to/from the g_game_state on load/save but we can avoid
    // that and just use g_game_state.in_water for simplicity.
    ui_set_sprite_overlay(1, party_sprite_positions[g_game_state.in_water][direction - 1]);
  }
}

// KEH: seg001:045A
void party_remove_member(int member)
{
  struct player_rec *player = &g_game_state.players[member];

  g_game_state.unknown_flags_table[player->unknown_49] &= ~0x01;
  player->name[0] = '\0';

  g_game_state.party_size--;

  for (int i = member; i < g_game_state.party_size; i++) {
    g_game_state.party_order[i] = g_game_state.party_order[i + 1];
    g_game_state.players[i] = g_game_state.players[i + 1];
  }
}

// KEH: seg000:0xBB93 - check party condition
int check_party_condition(int arg0)
{
  int i;

  for (i = 0; i < g_game_state.party_size; i++) {
    if (get_player_condition_status(&g_game_state.players[i]) < arg0) {
      return i;
    }
  }
  return g_game_state.party_size;
}

// KEH: seg000:0x98E3
void set_current_player_name(int player_idx)
{
  current_player_name = g_game_state.players[player_idx].name;
  // XXX:Should this function also return this for callers?
};

// KEH: seg000:CB19
// Print incapacitated message
void print_incapacitated(int player_num, uint16_t arg2)
{
  char buffer[42];

  struct player_rec *current_player = &g_game_state.players[player_num];

  snprintf(buffer, sizeof(buffer), "%s is incapacitated.", current_player->name);

  if (arg2 == 0) {
    ui_display_msg(buffer);
    return;
  }

  sub_B2F0(buffer, 0, 2);
}

static const char *poss_pronoun_tbl[] = {
  "its", "his", "her"
};

static const char *obj_pronoun_tbl[] = {
  "it", "him", "her"
};

const char *get_possessive_pronoun(uint8_t gender)
{
  return poss_pronoun_tbl[gender & 3];
}

const char *get_object_pronoun(uint8_t gender)
{
  return obj_pronoun_tbl[gender & 3];
}

// KEH: seg000:0x251E
void set_party_position(int x, int y)
{
  g_game_state.x_pos = x;
  g_game_state.y_pos = y;
  word_BEE8 = 0;
  dword_1EC04 = 0;
}

bool is_party_at(int8_t x, int8_t y)
{
  return (int16_t)x == (int16_t)g_game_state.x_pos &&
         (int16_t)y == (int16_t)g_game_state.y_pos;
}

// seg000:0x54D6
// Sums dexterity from living (condition > 0) party members,
// divides by 5, with a minimum result of 1.
int party_dex_score()
{
  int sum = 0;

  for (int i = 0; i < g_game_state.party_size; i++) {
    if (g_game_state.players[i].condition > 0) {
      sum += g_game_state.players[i].attributes[ATTR_DEXTERITY];
    }
  }

  int result = sum / 5;
  if (result == 0) {
    result = 1;
  }
  return result;
}
