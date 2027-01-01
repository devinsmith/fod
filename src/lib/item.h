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

#ifndef ITEM_H
#define ITEM_H

#include <stdint.h>

// 6 byte entry in the loot table at 0xD9DA
struct loot_entry {
  uint16_t count;    // +0  money amount, or number of this item remaining
  uint8_t  unk2;     // +2
  uint8_t  unk3;     // +3
  uint8_t  item_id;  // +4  1 == money
  uint8_t  unk5;     // +5
} __attribute__((packed));

#define ITEM_WEAPON 0x01
#define ITEM_ARMOR  0x02

// Item definition: 24 bytes, table from globals + 0x2A
struct item_def {
  char name[20];         // NUL-terminated
  uint8_t flags;         // 0x14
  uint8_t weapon_type;   // 0x15
  uint8_t effect_param;  // 0x16
  uint8_t effect_type;   // 0x17
};

// Ammo entry is 0x12 bytes
struct ammo_entry {
  uint8_t  hit_chance[10];        /* 0x00: guess, per range band (%) */
  uint16_t damage_min;            /* 0x0A: guess */
  uint16_t damage_max;            /* 0x0C: guess */
  uint8_t  ammo_item_id;          /* 0x0E: item_id of the ammo item */
  uint8_t  clip_size;             /* 0x0F: magazine capacity */
  uint8_t  unknown_10;            /* 0x10: 1 or 2 */
  uint8_t  unknown_11;            /* 0x11: 0 */
};

// Weapon type is 60 bytes, but mostly unknown.
struct weapon_type {
  char     fire_msg[20];          /* 0x00: "pops a shot at", ... NUL-terminated */
  uint8_t  unknown_14;            /* 0x14: 01, 02, 02 */
  uint8_t  unknown_15;            /* 0x15: 00 */
  uint8_t  unknown_16;            /* 0x16: 04, 06, 05 */
  uint8_t  unknown_17;            /* 0x17: 00 */
  uint8_t  flags;                 /* 0x18: 03 in all three; bit 0 = ranged */
  uint8_t  unknown_19;            /* 0x19: 0x32 (50) in all three */
  uint8_t  unknown_1A;            /* 0x1A: 0x63 (99) in all three */
  uint8_t  unknown_1B[3];         /* 0x1B */
  uint8_t  unknown_1E;            /* 0x1E: 05 in all three */
  uint8_t  unknown_1F[3];
  uint8_t  unknown_22;            /* 0x22: 03 in all three */
  uint8_t  unknown_23[11];
  uint8_t  unknown_2E;            /* 0x2E: 05 in all three */
  uint8_t  unknown_2F[9];
  uint16_t ammo_count;            /* 0x38 - Size of list below */
  struct ammo_entry *ammo_list_entry[5];  /* 0x3A - List of ammo entries, not all 5 slots are used. */
};

const struct item_def *get_item_def(int item_id);
const struct weapon_type *get_weapon_type(int item_id);
int weapon_range(uint8_t item_id, int16_t ammo_idx,
                 int16_t rounds, int16_t preferred, bool want_max);

#endif /* ITEM_H */
