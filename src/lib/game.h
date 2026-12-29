/*
 * Fountain of Dreams - Reverse Engineering Project
 *
 * Copyright (c) 2018-2020,2025 Devin Smith <devin@devinsmith.net>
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

#ifndef GAME_H
#define GAME_H

#include <assert.h> // For static_assert macro
#include <stddef.h>
#include <stdint.h>

#include "player.h"

// FOD: DSEG:0x231E - 0x31DE
// KEH: DSEG:0xBEEA - ?
// Should be 3776 bytes.
struct game_state {
  uint32_t save_count;

  uint8_t video_init; // 0x04
  uint8_t unknown_5;  // 0x05
  uint8_t video_mode; // 0x06
  uint8_t unknown_7;  // 0x07

  // 0-23 (hour of the day)
  uint8_t hour; // 0x08 (0xBEF2)
  // 0-59 (minute of the hour)
  uint8_t minute; // 0x09

  // Coordinates of the party on the map.
  int16_t x_pos; // 0x0A-0x0B
  int16_t y_pos; // 0x0C-0x0D

  uint32_t money; // 0x0E-0x11 (shared among all party members)

  // Store locations per map.
  uint8_t map_stack[10]; // 0x12
  uint8_t map_x[10];     // 0x1C
  uint8_t map_y[10];     // 0x26
  uint8_t map_depth;     // 0x30

  // Number of players in the party (0-5)
  uint8_t party_size; // 0x31 (0xBF1B)
  uint8_t party_order[5]; // 0x32

  uint8_t day_of_week; // 0x37 (0xBF21)
  uint16_t in_water;   // 0x38 - Indicates if player is standing in water.

  struct player_rec players[5]; // players  0x3A

  // KEH: DSEG:0xC5A0
  uint8_t unknown_flags_table[255];
  uint8_t  unknown_7B5;                    // 0x7B5
  uint16_t unknown_7B6;                    // 0x7B6, set to 0 on new game
  uint8_t  unknown_7B8[0xEC0 - 0x7B8];
} __attribute__((packed));

static_assert(offsetof(struct game_state, map_stack) == 0x12, "map_stack");
static_assert(offsetof(struct game_state, map_depth) == 0x30, "map_depth");
static_assert(offsetof(struct game_state, party_size) == 0x31, "party_size");
static_assert(offsetof(struct game_state, in_water) == 0x38, "in_water");
static_assert(offsetof(struct game_state, players) == 0x3A, "players");
static_assert(sizeof(struct game_state) == 3776, "game_state size");

extern struct game_state g_game_state;
extern const char *current_player_name;
extern int current_direction;
extern uint16_t word_BEE8;
extern uint32_t dword_1EC04;

extern uint16_t g_wanted_id[];
extern uint16_t g_cached_id[];

bool load_game_state();
bool save_game_state();
void save_initial_game_state();

bool is_near_player(int radius, int xpos, int ypos);
int distance_to_player(int x, int y);
int16_t step_direction(int8_t x, int8_t y, bool toward);
int check_party_condition(int arg0);
void set_current_player_name(int player_idx);
void set_direction(int direction);
void set_party_position(int x, int y);
void print_incapacitated(int player_num, uint16_t arg2);

void party_remove_member(int member);
int party_dex_score();

const char *get_possessive_pronoun(uint8_t gender);
const char *get_object_pronoun(uint8_t gender);
bool is_party_at(int8_t x, int8_t y);

#endif /* GAME_H */
