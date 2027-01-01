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

#include <stdio.h>
#include <stdlib.h>

#include "anim.h"
#include "compress.h"
#include "game.h"
#include "hexdump.h"
#include "level.h"
#include "monster.h"
#include "npc.h"
#include "random.h"
#include "resource.h"
#include "sfx.h"

struct level_meta {
  const char *disk_name;
  const char *disk_id;
  const char *map_file;
  const char *script_file;
  const char *ani_file;
};

// KEH: DSEG:0x0042
static struct level_meta k1_level = {
  "Disk 1",
  "Disk1",
  "kmap",
  "kscr",
  "kani"
};

// KEH: DSEG:0x005E
static struct level_meta k2_level = {
  "Disk 2",
  "Disk2",
  "kmap",
  "kscr",
  "kani"
};

// KEH: DSEG:0x007A
static struct level_meta f3_level = {
  "Disk 3",
  "Disk3",
  "fmap",
  "fscr",
  "fani"
};

// KEH: DSEG:0x0096
static struct level_meta d4_level = {
  "Disk 4",
  "Disk4",
  "dmap",
  "dscr",
  "dani"
};

static struct level_meta *levels[] = {
  &k1_level,
  &k2_level,
  &f3_level,
  &d4_level
};

#define MAX_MAP_PATCHES 150

struct map_patch {
 uint8_t map_id;           /* +0 */
 uint8_t x;                /* +1 */
 uint8_t y;                /* +2 */
 uint8_t flags;            /* +3: which parts of cell are valid */
 struct map_cell cell;     /* +4 */
};

struct map_patch_list {
  uint16_t count;
  struct map_patch entry[MAX_MAP_PATCHES];
};

struct map_patch_list data_C6A0 = {
  0, { 0 }
};

// KEH: DSEG:0xDDDE
static uint16_t word_DDDE = 0;

// KEH: DSEG:0x00EC
// Cached map table index (from map_ids look-up)
static uint16_t word_00EC = 0;

// KEH: DSEG:0x0125 - Map table indicies (size unknown, at least 28 (0x1C) bytes ?)
static const uint8_t map_ids[] = {
  0, 2, 2, 2, 2,
  3, 3, 3, 3, 3, 3, 3,
  2, 3, 2, 3, 3, 3, 1,
  1, 1, 1, 1, 1, 1, 1,
  1, 1, 2
};

// KEH: DSEG: 0xCDAC
static const char *level_phys_label = NULL;

// KEH: DSEG:0x00EA
static uint8_t byte_00EA = 0;

// KEH: DSEG:0x00E6 - pointer to encounter placement array (12-byte entries).
// The array layout: [2-byte count][12-byte entry 0][12-byte entry 1]...
// In the disassembly this points to 0xC6A0 which always has a value of 0.
static struct map_patch_list *map_patches = &data_C6A0;

// KEH: DSEG: 0xD9BC
static const char *level_scr_file = NULL;

static unsigned char level_scr_bytes[256];
// KEH: DSEG: 0xDBD2
unsigned char *scr_decompressed = NULL;

static unsigned char *level_map_base = NULL;
struct level_map *level_map;

// KEH: DSEG:D1DE
static unsigned char *ptr_D1DE = NULL;

// KEH: DSEG: 0xD284
const char *level_map_file = NULL;
unsigned char level_map_offsets[256];

// KEH: DSEG: 0xD286
struct map_cell *level_map_player_pos;

// KEH: DSEG: 0xD9D8
static uint16_t word_D9B8 = 0;

// KEH: DSEG: 0xD9D4
static uint16_t word_D9D4 = 0;

// KEH: DSEG:D9DA
unsigned char *loot_data = NULL;

// KEH: seg000:0x87E5
void save_level_map_if_dirty(int level)
{
  if (level == 0) {
    return;
  }

  if (!(level_map_base[5] & 0x80)) {
    return;
  }

  level_map_base[5] &= 0x7F;
  indexed_record_rw(level_map_file, level_map_base, level - 1,
      level_map_offsets, true);
}

#define CELL_HI5_SHIFT 11
#define CELL_HI5_MASK  0xF800u

#define CELL_MAP_OFFSET 0x414

static inline struct map_cell *lm_cells()
{
  return (struct map_cell *)(level_map_base + CELL_MAP_OFFSET);
}

// Returns the cell at (x, y), or NULL if out of range.
struct map_cell *map_cell_at(struct level_map *m, int x, int y)
{
  if (x < 0 || x >= m->map_width || y < 0 || y >= m->map_height) {
    return NULL;
  }

  return &lm_cells()[y * m->map_width + x];
}

struct map_cell *map_cell_idx(struct level_map *m, int idx)
{
  int max = m->map_width * m->map_height;
  if (idx < 0 || idx > max) {
    return NULL;
  }

  return &lm_cells()[idx];
}

static inline void cell_set_value(struct map_cell *c, uint16_t val)
{
  c->word0 = (c->word0 & ~CELL_HI5_MASK)
           | (uint16_t)((val & 0x1F) << CELL_HI5_SHIFT);
}

// KEH: seg000:0x2AB2
// Set the 5 bit field (bits 11-15 of word0) of the cell at (x, y)
void level_set_cell(int x, int y, uint16_t val)
{
  struct map_cell *cell = map_cell_at(level_map, x, y);   // map = (struct level_map *)level_map_base
  if (!cell) {
    return;
  }

  cell_set_value(cell, val);
}

// KEH: seg000:0xD19
// Place an NPC at map cell (x, y) if nearby.
void level_set_cell_nearby(int radius, int x, int y, uint16_t val)
{
  struct map_cell *cell = map_cell_at(level_map, x, y);
  if (!cell) {
    return;
  }

  cell->word0 &= ~CELL_HI5_MASK;
  if (is_near_player(radius, x, y)) {
    cell_set_value(cell, val);
  }
}

// KEH: seg000:0xD78
void level_mark_entity_cells()
{
  int val1 = level_map->npc_count;
  int val2 = level_map->creature_count;

  uint8_t unknowns[4];
  int offset;

  for (int i = 0; i < val1; i++) {

    offset = i * 0x68;
    unknowns[0] = npc_base[0x65 + offset];
    unknowns[1] = npc_base[0x5c + offset];
    unknowns[2] = npc_base[0x5B + offset];
    unknowns[3] = npc_base[0x5F + offset];

    level_set_cell_nearby(unknowns[3], unknowns[2], unknowns[1], unknowns[0]);
  }

  for (int i = 0; i < val2; i++) {
    offset = i * 0x66;
    unknowns[0] = ptr_D1DE[5 + offset];
    unknowns[1] = ptr_D1DE[2 + offset];
    unknowns[2] = ptr_D1DE[3 + offset];
    unknowns[3] = ptr_D1DE[0xC + offset];

    if ((ptr_D1DE[9 + offset] & 0xF) != 0) {
      level_set_cell_nearby(unknowns[0], unknowns[1], unknowns[2], unknowns[3]);
    }
  }
}

void level_map_init()
{
  // It's unclear how large this should be.
  level_map_base = (unsigned char *)malloc(0x10000);
  level_map = (struct level_map *)level_map_base;
}

void level_map_free()
{
  free(level_map_base);
}

enum { PATCH_WORD0 = 0x80, PATCH_FIELDS = 0x40, PATCH_SCRIPT = 0x20 };

// KEH: seg001:04C4
static void apply_map_patches(int id)
{
  if (map_patches == NULL) {
    return;
  }

  uint16_t count = map_patches->count;

  int kept = 0;

  for (uint16_t i = 0; i < count; i++) {
    struct map_patch p = map_patches->entry[i];

    if (p.map_id != id) {
      map_patches->entry[kept++] = p;  // keep, closing any gap
      continue;
    }

    uint16_t index = (uint16_t)(p.y * level_map->map_width + p.x);
    struct map_cell *cell = map_cell_idx(level_map, index);

    if (p.flags & PATCH_WORD0) {
      // top 5 bits of the existing cell survive
      cell->word0 = (cell->word0 & 0xF800) | p.cell.word0;
    }
    if (p.flags & PATCH_FIELDS) {
      cell->b3 = p.cell.b3;
      cell->w4 = p.cell.w4;
      // bit 7 of the existing b2 survives
      cell->b2 = p.cell.b2 | (cell->b2 & 0x80);
    }
    if (p.flags & PATCH_SCRIPT) {
      cell->script_offset = p.cell.script_offset;
    }
  }

  if (kept != count) {
    map_patches->count = kept;
    level_map->filler_tile |= 0x8000;          // or byte es:[bx+5], 80h
  }
}

struct monster_group *level_get_monster_group(int idx)
{
  size_t off = (size_t)level_map->creature_offset + (size_t)idx * sizeof(struct monster_group);
  return (struct monster_group *)(level_map_base + off);
}

struct npc_entry *level_get_npc_entry(int idx)
{
  size_t off = (size_t)level_map->npc_offset + (size_t)idx * sizeof(struct npc_entry);
  return (struct npc_entry *)(level_map_base + off);
}

// Loads level script?
void sub_22(int arg)
{
  for (int i = 0; i < 3; i++) {
    g_cached_id[i] = 0xFFFF;
  }

  // We know indexed_record_rw can only read a max of 64k.
  unsigned char *scr_data = (unsigned char *)malloc(1 << 16);

  indexed_record_rw(level_scr_file, scr_data, arg - 1, level_scr_bytes, false);
  //hexdump(scr_data, 32);

  // First two bytes are length?
  uint16_t word_DBD6 = *((uint16_t *)scr_data);
  printf("Total uncompressed script size: %d\n", word_DBD6);

  if (scr_decompressed != NULL) {
    free(scr_decompressed);
  }
  scr_decompressed = (unsigned char *)malloc(word_DBD6);
  decompress(scr_data + 4, scr_decompressed, word_DBD6);
  free(scr_data);

  //hexdump(scr_decompressed, 32);
}

// KEH: seg000:0x8C
// Loads and initializes map/area data for a given area index (arg0).
// Caches the area index and map index to avoid redundant file loads.
// Parses the map header to compute pointers for encounters, items, etc.
void sub_8C(int arg0)
{
  if (arg0 == byte_00EA) {
    return;
  }

  save_level_map_if_dirty(byte_00EA);
  byte_00EA = arg0;

  uint16_t map_index = map_ids[arg0];
  printf("%s: Loading map: %d\n", __func__, map_index);

  // If map index changed, load the map data
  if (word_00EC != map_index) {
    word_00EC = map_index;

    level_map_file = levels[map_index]->map_file;
    level_scr_file = levels[map_index]->script_file;
    level_ani_file = levels[map_index]->ani_file;
    level_phys_label = levels[map_index]->disk_id;

    read_file(level_map_file, level_map_offsets, 112);
    read_file(level_scr_file, level_scr_bytes, 112);
    read_file(level_ani_file, level_ani_bytes, 212);
  }

  // Load decompressed map data from level_map_file into level_map_base
  // arg0_byte - 1 is the sub-index within the level_map_file file
  indexed_record_rw(level_map_file, level_map_base, arg0 - 1, level_map_offsets, false);
  printf("Level map large:\n");
  hexdump(level_map_base, 32);

  apply_map_patches(arg0);

  // Parse header relative offsets into absolute pointers within level_map_base.
  // The map header at offset 0x404 has 5 uint16_t offsets, each added to the
  // base of level_map_base to form a data pointer.
  unsigned char *base = level_map_base;

  // [0x404] encounter/event data inside level_map_base
  word_D9B8 = level_map->unknown_404;

  // [0x406] used by sub_D8CD: array of 0x68-byte npc entries
  npc_base = level_map_base + level_map->npc_offset;

  // [0x408]
  word_D9D4 = level_map->offset_408;

  // [0x40A]
  ptr_D1DE = level_map_base + *(uint16_t *)(base + 0x40A);

  // [0x40C] encounter/item data
  loot_data = level_map_base + level_map->loot_offset;

  // Compute level_map_player_pos from party position
  level_map_player_pos = map_cell_at(level_map, g_game_state.x_pos, g_game_state.y_pos);

  sub_22(arg0);
}

// KEH: seg000:0x73C9
static void scale_group_hp(uint8_t spread_pct, uint16_t hp_max_per_level,
                           uint16_t *out_hp, uint8_t *out_level)
{
  int16_t sum = 0;

  for (unsigned i = 0; i < g_game_state.party_size; i++) {
    sum += g_game_state.players[i].max_condition;
  }

  int16_t avg    = sum / (int16_t)g_game_state.party_size;
  int16_t spread = (int16_t)(avg * spread_pct) / 100;   // 16-bit imul truncation

  int16_t lo = avg - spread;  if (lo < 1)    lo = 1;
  int16_t hi = avg + spread;  if (hi > 9999) hi = 9999;

  *out_hp = game_random_range(lo, hi);

  uint8_t lvl = (uint8_t)((int16_t)*out_hp / (int16_t)hp_max_per_level);
  if (lvl < 1)  lvl = 1;                         // clamp happens AFTER the byte truncation
  if (lvl > 99) lvl = 99;
  *out_level = lvl;
}

// KEH: seg000:0x7470
void init_monster_group(struct monster_group *g)
{
  g->prev_x = g->x;
  g->prev_y = g->y;
  g->radius = 1;
  g->move_range = 1;
  g->speed = 1;
  g->energy = 0;

  for (unsigned i = 0; i < g->member_count; i++) {
    struct group_member *m = &g->members[i];
    g->active_mask |= (uint8_t)(1u << i);

    const struct monster_def *mon = get_monster_def(m->monster_id);
    if (mon->stat_37 > g->radius) g->radius = mon->stat_37;
    if (mon->stat_36 > g->move_range) g->move_range = mon->stat_36;
    if (mon->stat_35 > g->speed) g->speed = mon->stat_35;

    m->count = m->max_count;
    if (m->size_chance < 100) {
      if (m->size_chance >= game_random_range(1, 100)) {
        m->count = game_random_range(1, m->max_count);
      } else {
        m->count = 1;
      }
    }

    for (unsigned j = 0; j < m->count; j++) {
      m->status[j] = 0;
      if (g->flags & 0x38) {
        uint16_t out_hp;
        scale_group_hp(g->unknown_07, mon->hp_max_per_level, &out_hp, &m->level);
        m->hp[j] = out_hp;
      } else {
        m->hp[j] = game_random_range(
            (uint16_t)(mon->hp_min_per_level * m->level),
            (uint16_t)(mon->hp_max_per_level * m->level));
      }
    }
  }

  level_set_cell_nearby(g->radius, g->x, g->y, g->marker);
  word_DDDE = 1;
}

// KEH: seg000:0x7E09
void sub_7E09()
{
  level_map->filler_tile |= 0x8000;
}

// KEH: seg000:0x8B69
// value -> field A (8 bits: low 7 in b3, MSB in b2 bit 0)
// extra -> field B (16 bits: low 15 in w4, MSB in b2 bit 1)
static void map_cell_set_packed(struct map_cell *cell, uint8_t value, uint16_t extra)
{
  cell->b3 = value & 0x7F;
  cell->w4 = extra & 0x7FFF;
  cell->b2 = (cell->b2 & ~0x03)
           | ((value >> 7) & 1)        // bit 7 -> b2 bit 0
           | ((extra >> 14) & 2);      // bit 15 -> b2 bit 1
}

// KEH: seg000:0x8BBB
void level_cell_op(struct map_cell *cell, uint8_t op, uint16_t arg, uint16_t extra)
{
  switch (op) {
  case 0x19:
  case 0x1C: {
    uint16_t cur = cell->word0;
    if (arg != (cur & 0x07FF)) {
      cell->word0 = arg | (cur & 0xF800);
      if (!bool_DAE6) {
        redraw_map_view();
      }
    }
    break;
  }
  case 0x1A:
  case 0x1D:
    map_cell_set_packed(cell, arg, extra);
    break;
  case 0x1B:
  case 0x1E:
    cell->script_offset = arg;
    break;
  default:
    break;
  }
  sub_7E09();
}

// KEH: seg000:0x8C32
void change_map_cell(uint8_t op, uint8_t map_id, int8_t x, int8_t y, uint16_t a, uint16_t b)
{
  if (g_game_state.map_stack[g_game_state.map_depth] == map_id) {
    struct map_cell *c = map_cell_at(level_map, x, y);
    level_cell_op(c, op, a, b);
  }

  /* Checked before searching, so a full list also refuses updates */
  if (map_patches->count == MAX_MAP_PATCHES) {
    play_sound(5);
    ui_display_msg("Flushing Needed!!");
    return;
  }

  struct map_patch *p = NULL;
  for (int i = 0; i < map_patches->count; i++) {
    struct map_patch *e = &map_patches->entry[i];
    if (e->map_id == map_id && e->x == (uint8_t)x && e->y == (uint8_t)y) {
      p = e;
      break;
    }
  }

  if (p == nullptr) {
    p = &map_patches->entry[map_patches->count++];
    p->map_id = map_id;
    p->x = x;
    p->y = y;
    p->flags = 0;
    p->cell.b2 = 0;
    p->cell.b3 = 0;
    p->cell.word0 = 0;
    p->cell.w4 = 0;
    /* w6 is left as it was; only meaningful with PATCH_SCRIPT */
  }

  switch (op) {
  case 0x1C:
    p->flags |= PATCH_WORD0;
    p->cell.word0 = a & 0x07FF;     /* "and ah, 7" keeps the low 11 bits */
    break;
  case 0x1D:
    p->flags |= PATCH_FIELDS;
    map_cell_set_packed(&p->cell, (uint8_t)a, b);  /* fills b2, b3, w4 */
    break;
  case 0x1E:
    p->flags |= PATCH_SCRIPT;
    p->cell.script_offset = a;
    break;
  }
}

// KEH: seg000:0x2C0F
// Returns false (blocked) or true (passable)
bool is_walkable(int x, int y)
{
  if (y < 0 || y >= level_map->map_height) {
    // out of bounds
    return false;
  }
  if (x < 0 || x >= level_map->map_width) {
    // out of bounds
    return false;
  }

  struct map_cell *cell = map_cell_at(level_map, x, y);
  if (!(cell->b2 & 1))
    return false;

  int count = level_map->npc_count;
  for (int i = 0; i < count; i++) {
    unsigned char *entry = npc_base + (i * 0x68);
    if (entry[0x5B] == (uint8_t)x && entry[0x5C] == (uint8_t)y) {
      // npc at location
      return false;
    }
  }

  count = level_map->creature_count;
  for (int i = 0; i < count; i++) {
    unsigned char *entry = ptr_D1DE + (i * 0x66);
    if ((entry[9] & 0xF) != 0 && entry[2] == (uint8_t)x && entry[3] == (uint8_t)y) {
      // Creature at location
      return false;
    }
  }

  return true;
}
