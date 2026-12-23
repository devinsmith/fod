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

#ifndef MONSTER_H
#define MONSTER_H

#include <cstdint>

// Typically comes from ARCHTYPE
struct monster_def {                 // 0x40
  uint8_t  unknown_00[0x30];
  uint16_t hp_min_per_level;         // 0x30
  uint16_t hp_max_per_level;         // 0x32
  uint8_t  unknown_34;
  uint8_t  stat_35, stat_36, stat_37;
  uint8_t  unknown_38[8];
} __attribute__((packed));

const struct monster_def *get_monster_def(int mid);

#endif // MONSTER_H
