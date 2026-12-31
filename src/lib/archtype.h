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

#ifndef ARCHTYPE_H
#define ARCHTYPE_H

#include <cassert> // For static_assert macro
#include <cstddef>
#include <cstdint>

// 0x80 bytes
struct class_rec {
  char name[0x20];              // The size here is not correct.
  uint8_t unknown[12];          // 0x20
  uint8_t  caps[0x48];          // 0x2C
  uint16_t max_condition_cap;   // 0x74
  uint8_t  unknown_76[4];
  uint16_t default_armor_class;  // 0x7A
  uint8_t  unknown_7C[4];
} __attribute__((packed));

static_assert(offsetof(struct class_rec, max_condition_cap) == 0x74, "max_condition_cap");
static_assert(offsetof(struct class_rec, default_armor_class) == 0x7A, "default_armor_class");
static_assert(sizeof(struct class_rec) == 128, "class_rec size");

bool archtype_load(const char *filename);
struct class_rec *archtype_record(int profession);
const char *archtype_name(int profession);

#endif // ARCHTYPE_H
