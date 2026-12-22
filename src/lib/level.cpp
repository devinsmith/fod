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
#include "npc.h"
#include "resource.h"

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

struct unknown_C6A0 {
  uint16_t count;
};

struct unknown_C6A0 data_C6A0 = {
  0
};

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
static struct unknown_C6A0 *word_00E6 = &data_C6A0;

// KEH: DSEG: 0xD9BC
static const char *level_scr_file = NULL;

static unsigned char level_scr_bytes[256];
// KEH: DSEG: 0xDBD2
unsigned char *scr_decompressed = NULL;

static unsigned char *level_map_large = NULL;
struct level_map *level_map;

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

  if (!(level_map_large[5] & 0x80)) {
    return;
  }

  level_map_large[5] &= 0x7F;
  indexed_record_rw(level_map_file, level_map_large, level - 1,
      level_map_offsets, true);
}

#define CELL_HI5_SHIFT 11
#define CELL_HI5_MASK  0xF800u

#define CELL_MAP_OFFSET 0x414

static inline struct map_cell *lm_cells()
{
  return (struct map_cell *)(level_map_large + CELL_MAP_OFFSET);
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
  struct map_cell *cell = map_cell_at(level_map, x, y);   // map = (struct level_map *)level_map_large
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
  level_map_large = (unsigned char *)malloc(0x10000);
  level_map = (struct level_map *)level_map_large;
}

void level_map_free()
{
  free(level_map_large);
}

#if 0
static struct level_map *lm_hdr()
{
  return (struct level_map *)level_map_large;
}
#endif

#if 0
static inline struct map_cell *lm_cells(const struct level_map_ref *m)
{ return (struct map_cell *)(m->base + 0x414); }

static inline struct map_cell *lm_cell(const struct level_map_ref *m, int x, int y)
{
    struct level_map_header *h = lm_hdr(m);
    return &lm_cells(m)[y * h->map_width + x];
}
#endif

// KEH: seg001:04C4
static void apply_map_patches(int arg)
{
  if (word_00E6 == NULL) {
    return;
  }

  uint16_t count = word_00E6->count;

  if (count > 0) {
    printf("%s: unimplemented, count = %d\n", __func__, count);
  }
}

// Loads level script?
void sub_22(int arg)
{
  g_cached_id[0] = 0xFFFF;
  g_cached_id[1] = 0xFFFF;
  g_cached_id[2] = 0xFFFF;

  // We know indexed_record_rw can only read a max of 64k.
  unsigned char *scr_data = (unsigned char *)malloc(1 << 16);

  indexed_record_rw(level_scr_file, scr_data, arg - 1, level_scr_bytes, false);
  hexdump(scr_data, 32);

  // First two bytes are length?
  uint16_t word_DBD6 = *((uint16_t *)scr_data);
  printf("Total uncompressed size: %d\n", word_DBD6);

  if (scr_decompressed != NULL) {
    free(scr_decompressed);
  }
  scr_decompressed = (unsigned char *)malloc(word_DBD6);
  decompress(scr_data + 4, scr_decompressed, word_DBD6);
  free(scr_data);

  hexdump(scr_decompressed, 32);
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

  // Load decompressed map data from level_map_file into level_map_large
  // arg0_byte - 1 is the sub-index within the level_map_file file
  indexed_record_rw(level_map_file, level_map_large, arg0 - 1, level_map_offsets, false);
  printf("Level map large:\n");
  hexdump(level_map_large, 32);

  apply_map_patches(arg0);

  // Parse header relative offsets into absolute pointers within level_map_large.
  // The map header at offset 0x404 has 5 uint16_t offsets, each added to the
  // base of level_map_large to form a data pointer.
  unsigned char *base = level_map_large;

  // [0x404] encounter/event data inside level_map_large
  word_D9B8 = level_map->unknown_404;

  // [0x406] used by sub_D8CD: array of 0x68-byte npc entries
  npc_base = level_map_large + level_map->npc_offset;

  // [0x408]
  word_D9D4 = level_map->offset_408;

  // [0x40A]
  ptr_D1DE = level_map_large + *(uint16_t *)(base + 0x40A);

  // [0x40C] encounter/item data
  loot_data = level_map_large + level_map->loot_offset;

  // Compute level_map_player_pos from party position
  level_map_player_pos = map_cell_at(level_map, g_game_state.x_pos, g_game_state.y_pos);

  sub_22(arg0);
}
