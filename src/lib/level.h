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

#ifndef LEVEL_H
#define LEVEL_H

#include <assert.h> // For static_assert macro
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "game.h"

#ifdef __cplusplus
extern "C" {
#endif

// Within level map, cells start at 0x414.
// 8 bytes per cell, unknown what each means.
struct map_cell {
  uint16_t word0;
  uint8_t b2;
  uint8_t b3;
  uint16_t w4;
  uint16_t script_offset;
} __attribute__((packed));

static_assert(sizeof(struct map_cell) == 8, "map_cell must be 8 bytes");

struct level_map {
  uint16_t map_width;        // 0x00 - tiles wide
  uint16_t map_height;       // 0x02 - tiles high
  uint16_t filler_tile;      // 0x04 - tile used for out-of-bounds display
  uint8_t  minute_inc;       // 0x06 - minute advancement per tick on overworld
  uint8_t  spawn_pct;        // 0x07
  uint8_t  spawn_count;      // 0x08
  uint8_t  npc_count;        // 0x09 - number of NPC entries
  uint8_t  unknown_0A;       // 0x0A
  uint8_t  creature_count;   // 0x0B - number of creature entries (ptr_D1DE)
  uint8_t  unknown_0C;       // 0x0C
  uint8_t  boundary_msg;     // 0x0D - movement-blocked message index
  uint8_t  unknown_0E[0x1E - 0x0E];  // 0x0E - 0x1D (16 bytes)
  uint16_t npc_stored;       // 0x1E - number of NPCs stored
  struct player_rec stored_npc[3]; // 0x20 - 0x404
  uint16_t unknown_404;
  uint16_t npc_offset;       // 0x406
  uint16_t offset_408;       // 0x408
  uint16_t creature_offset;  // 0x40A
  uint16_t loot_offset;      // 0x40C
  uint16_t unknown_40E[3];   // 0x40E, 0x410, 0x412: maybe more offsets?
                             // A variable number of cells start at 0x414
} __attribute__((packed));

static_assert(offsetof(struct level_map, boundary_msg)   == 0x0D,  "boundary_msg");
static_assert(offsetof(struct level_map, npc_stored)     == 0x1E,  "npc_stored");
static_assert(offsetof(struct level_map, npc_offset)     == 0x406, "npc_offset");

struct group_member {                // 0x16 bytes, packed.
  uint8_t  monster_id;               // 0x00
  uint8_t  level;                    // 0x01
  uint16_t hp[4];                    // 0x02
  uint8_t  status[4];                // 0x0A
  uint8_t  max_count;                // 0x0E
  uint8_t  count;                    // 0x0F
  uint8_t  unknown_10[2];            // 0x10
  uint8_t  size_chance;              // 0x12
  uint8_t  weapon_id;                // 0x13
  uint8_t  unknown_14[2];            // 0x14
} __attribute__((packed));

static_assert(sizeof(struct group_member) == 0x16, "group_member must be 0x16 bytes");

// Represents a group/pack of monsters/enemies.
// There is a maximum of 4 monsters in a pack.
struct monster_group {        // 0x66 bytes, packed
  int8_t  x;                // 0x00
  int8_t  y;                // 0x01
  int8_t  prev_x;           // 0x02 - Previous location (x)
  int8_t  prev_y;           // 0x03 - Previous location (y)
  uint8_t move_range;       // 0x04
  uint8_t radius;           // 0x05
  uint8_t flags;            // 0x06
  uint8_t unknown_07;       // 0x07
  uint8_t member_count;     // 0x08
  uint8_t active_mask;      // 0x09 (low order bits (0-3) indicate which
                            //       members are active, high order bits
                            //       are unknown)
  uint8_t energy;           // 0x0A - Energy to overcome party dexterity
  uint8_t speed;            // 0x0B - This could also be strength?
  uint8_t marker;           // 0x0C
  uint8_t ttl;              // 0x0D  0 = empty, 0xFF = just spawned
  struct group_member members[4]; // 0x0E
} __attribute__((packed));

static_assert(offsetof(struct monster_group, ttl)   == 0x0D,  "ttl");
static_assert(sizeof(struct monster_group) == 0x66, "monster_group must be 0x66 bytes");

struct npc_entry {                          /* 0x68 bytes */
  char name[0x18];
  uint8_t attributes[11];           /* 0x18, same offset as player_rec */
  uint8_t unk_23[0x44 - 0x23];
  int16_t condition;                /* 0x44, same offset as player_rec */
  uint8_t unk_46[0x5B - 0x46];
  int8_t  x, y;                     /* 0x5B, 0x5C */
  uint8_t unk_5D;                   /* skipped if < 0x79 */
  uint8_t move_range, show_range;   /* 0x5E, 0x5F */
  uint8_t unk_60;                   /* skipped if 0xFF */
  uint8_t unk_61[3];
  uint8_t energy;                   /* 0x64 */
  uint8_t marker;                   /* 0x65 */
  uint8_t unk_66[2];
} __attribute__((packed));

static_assert(sizeof(struct npc_entry) == 0x68, "npc_entry must be 0x68 bytes");

extern struct level_map *level_map;
extern const char *level_map_file;
extern unsigned char level_map_offsets[256];
extern struct map_cell *level_map_player_pos;
extern unsigned char *loot_data;

struct monster_group *level_get_monster_group(int idx);
struct npc_entry *level_get_npc_entry(int idx);

struct map_cell *map_cell_at(struct level_map *m, int x, int y);
struct map_cell *map_cell_idx(struct level_map *m, int idx);
void level_set_cell(int x, int y, uint16_t val);
void level_set_cell_nearby(int radius, int x, int y, uint16_t val);
void level_cell_op(struct map_cell *cell, uint8_t op, uint16_t arg, uint16_t extra);
void level_mark_entity_cells();
void change_map_cell(uint8_t op, uint8_t map_id, int8_t x, int8_t y, uint16_t a, uint16_t b);
void save_level_map_if_dirty(int level);
void level_map_init();
void level_map_free();
void sub_7E09();
void sub_8C(int arg0);
void sub_22(int arg);
void init_monster_group(struct monster_group *g);
bool is_walkable(int x, int y);

#ifdef __cplusplus
}
#endif

#endif /* LEVEL_H */
