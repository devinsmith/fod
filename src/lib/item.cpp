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

#include "item.h"

static const struct item_def item_defs[] = {
    { "Null Item", 0x20, 0x00, 0x00, 0x00 },
    { "Dollars", 0xC0, 0x00, 0x00, 0x00 },
    { ".22 Handgun", 0xC1, 0x00, 0x00, 0x00 },
    { ".45 Colt Pistol", 0xC1, 0x01, 0x00, 0x00 },
    { "9mm Browning Pistol", 0xC1, 0x02, 0x00, 0x00 },
    { "Ochoa's Rifle", 0xC1, 0x03, 0x00, 0x00 },
    { "Elephant Gun", 0xC1, 0x04, 0x00, 0x00 },
    { "Shotgun", 0xC1, 0x05, 0x00, 0x00 },
    { "Uzi", 0xC1, 0x06, 0x00, 0x00 },
    { "Clown MegaUzi", 0xC1, 0x07, 0x00, 0x00 },
    { "Clown Mega Uzi", 0xC1, 0x08, 0x00, 0x00 },
    { "AK-47 Assault Rifle", 0xC1, 0x09, 0x00, 0x00 },
    { ".22 Clip", 0xC0, 0x00, 0x00, 0x00 },
    { ".38 Clip", 0xC0, 0x00, 0x00, 0x00 },
    { ".45 Clip (7)", 0xC0, 0x00, 0x00, 0x00 },
    { ".45 Clip (30)", 0xC0, 0x00, 0x00, 0x00 },
    { ".50 Clip", 0xC0, 0x00, 0x00, 0x00 },
    { "5.56mm Clip (20)", 0xC0, 0x00, 0x00, 0x00 },
    { "5.56mm Clip (30)", 0xC0, 0x00, 0x00, 0x00 },
    { "7.62mm Clip (5)", 0xC0, 0x00, 0x00, 0x00 },
    { "7.62mm Clip (18)", 0xC0, 0x00, 0x00, 0x00 },
    { "7.62mm Clip (30)", 0xC0, 0x00, 0x00, 0x00 },
    { "9mm Clip (13)", 0xC0, 0x00, 0x00, 0x00 },
    { "9mm Clip (30)", 0xC0, 0x00, 0x00, 0x00 },
    { "9mm Clip (40)", 0xC0, 0x00, 0x00, 0x00 },
    { "Shotgun Shells", 0xC0, 0x00, 0x00, 0x00 },
    { "Grenade", 0xC1, 0x0A, 0x00, 0x00 },
    { "Plastic Explosives", 0xC1, 0x0B, 0x00, 0x00 },
    { "TNT", 0xC1, 0x0C, 0x00, 0x00 },
    { "Gas Balloons", 0xC0, 0x00, 35, 0x07 },
    { "Flamethrower", 0xC1, 0x0D, 0x00, 0x00 },
    { "Napalm Cannister", 0xC0, 0x00, 0x00, 0x00 },
    { "Machete", 0xC1, 0x0E, 0x00, 0x00 },
    { "Meat Cleaver", 0xC1, 0x0F, 0x00, 0x00 },
    { "Carving Knife", 0xC1, 0x10, 0x00, 0x00 },
    { "Cane Knife", 0xC1, 0x11, 0x00, 0x00 },
    { "Scalpel", 0xC1, 0x12, 0x00, 0x00 },
    { "Pool Cue", 0xC1, 0x13, 0x00, 0x00 },
    { "Garcia Sunday Vest", 0xC6, 0x02, 0x00, 0x00 },
    { "Shagreen Vest", 0xC6, 0x02, 0x00, 0x00 },
    { "Shagreen suit", 0xC2, 0x03, 0x00, 0x00 },
    { "Leather Vest", 0xC6, 0x01, 0x00, 0x00 },
    { "Leather Suit", 0xC2, 0x02, 0x00, 0x00 },
    { "Flak Vest", 0xC6, 0x03, 0x00, 0x00 },
    { "Flak Suit", 0xC2, 0x04, 0x00, 0x00 },
    { "Rad Suit", 0xC2, 0x05, 0x00, 0x00 },
    { "Obeah Necklace", 0xCA, 0x01, 0x00, 0x00 },
    { "Kevlar Vest", 0xC6, 0x04, 0x00, 0x00 },
    { "Kevlar Suit", 0xC2, 0x05, 0x00, 0x00 },
    { "Leather Cap", 0xCA, 0x01, 0x00, 0x00 },
    { "Riot Helmet", 0xCA, 0x02, 0x00, 0x00 },
    { "Kevlar Derby", 0xCA, 0x02, 0x00, 0x00 },
    { "Flo's Chapeau", 0xCA, 0x03, 0x00, 0x00 },
    { "Strongbox Key", 0xC0, 0x00, 35, 0x07 },
    { "Jewelry", 0xC0, 0x00, 20, 0x07 },
    { "Canteen", 0xC0, 0x00, 0x00, 0x00 },
    { "Canteen, Sea Water", 0xC0, 0x00, 0x00, 0x00 },
    { "Empty Canteen", 0xC0, 0x00, 0x00, 0x00 },
    { "Vial of Sea Water", 0xC0, 0x00, 0x00, 0x00 },
    { "Empty Vial", 0xC0, 0x00, 0x00, 0x00 },
    { "DeSoto Rum", 0xC4, 0x00, 0x00, 0x00 },
    { "DeSoto's XXX Finest", 0xC4, 0x00, 0x00, 0x00 },
    { "Chateau Pierrot", 0xC4, 0x00, 0x00, 0x00 },
    { "Empty Bottle", 0xC0, 0x00, 0x00, 0x00 },
    { "Bottle of Sea Water", 0xC0, 0x00, 0x00, 0x00 },
    { "Broken Bottle", 0xC0, 0x00, 0x00, 0x00 },
    { "Brewhoe Nostrum", 0xC0, 0x00, 10, 0x00 },
    { "Voodoo Tonic", 0xC0, 0x00, 5, 0x00 },
    { "Voodoo Elixir", 0xC0, 0x00, 5, 0x00 },
    { "Voodoo Cologne", 0xC0, 0x00, 0x00, 0x00 },
    { "Guard's Journal", 0xC0, 0x00, 0x23, 0x07 },
    { "Imelda's Letters", 0xC0, 0x00, 0x00, 0x00 },
    { "Mario's Diary", 0xC0, 0x00, 0x19, 0x07 },
    { "DeSoto Vault Key", 0xC0, 0x00, 0x23, 0x07 },
    { "Clown Master Key", 0xC0, 0x00, 0x2D, 0x07 },
    { "Red Key", 0xC0, 0x00, 0x2D, 0x07 },
    { "Black Key", 0xC0, 0x00, 0x2D, 0x07 },
    { "Garcia's Key", 0xC0, 0x00, 0x32, 0x07 },
    { "Van Gogh painting", 0xC0, 0x00, 0x23, 0x07 },
    { "Pollack painting", 0xC0, 0x00, 0x23, 0x07 },
    { "Ojnab painting", 0xC0, 0x00, 0x23, 0x07 },
    { "Velvet Elvis", 0xC0, 0x00, 0x55, 0x07 },
    { "Bust of Beethoven", 0xC0, 0x00, 0x00, 0x00 },
    { "Mutant Badge", 0xDC, 0x00, 0x00, 0x03 },
    { "Clown Make up", 0xC0, 0x00, 0x4B, 0x07 },
    { "Silverware", 0xC0, 0x00, 0x00, 0x00 },
    { "Spark Plug", 0xC0, 0x00, 0x00, 0x00 },
    { "Bandage", 0xC0, 0x00, 0x00, 0x00 },
    { "50' Rope", 0xC0, 0x00, 0x00, 0x00 },
    { ".38 Police Special", 0xC1, 0x14, 0x00, 0x00 },
    { "Remington 700 Rifle", 0xC1, 0x15, 0x00, 0x00 },
    { "M16A1 Assault Rifle", 0xC1, 0x16, 0x00, 0x00 },
    { "MAC10", 0xC1, 0x17, 0x00, 0x00 },
    { "Shovel", 0xC0, 0x00, 0x00, 0x00 },
    { "Mechanic Toolkit", 0xC0, 0x00, 0x00, 0x00 },
    { "Electronics Tools", 0xC0, 0x00, 0x00, 0x00 },
    { "Obeah Talisman", 0xDC, 0x00, 0x00, 0x01 },
    { "DeSoto Amulet", 0xDC, 0x00, 0x00, 0x00 },
    { "Miami PD Badge", 0xDC, 0x00, 0x00, 0x02 },
    { "Vial, Healing Water", 0xC8, 0x00, 0x00, 0x00 },
    { "Vial, Sea Water", 0xC0, 0x00, 0x00, 0x00 },
    { "Vial, alcohol", 0xC0, 0x00, 0x00, 0x00 },
    { "Canteen, Heal Water", 0xC8, 0x00, 0x00, 0x00 },
    { "Canteen, alcohol", 0xC0, 0x00, 0x00, 0x00 },
    { "Bottle, Heal Water", 0xC8, 0x00, 0x00, 0x00 },
    { "Bottle of alcohol", 0xC0, 0x00, 0x00, 0x00 },
    { "Bottle, blue tap", 0xC0, 0x00, 0x00, 0x00 },
    { "Bottle, green tap", 0xC0, 0x00, 0x00, 0x00 },
    { "Bottle, violet tap", 0xC8, 0x00, 0x00, 0x00 },
    { "Canteen, blue tap", 0xC0, 0x00, 0x00, 0x00 },
    { "Canteen, green tap", 0xC0, 0x00, 0x00, 0x00 },
    { "Canteen, violet tap", 0xC8, 0x00, 0x00, 0x00 },
    { "Vial, blue tap", 0xC0, 0x00, 0x00, 0x00 },
    { "Vial, green tap", 0xC0, 0x00, 0x00, 0x00 },
    { "Vial, violet tap", 0xC8, 0x00, 0x00, 0x00 },
    { "Imelda's brooch", 0xC0, 0x00, 0x23, 0x07 },
    { "Personal Radio", 0xC0, 0x00, 0x23, 0x07 },
    { "Rubber Boots", 0xC0, 0x00, 0x23, 0x07 },
};

const size_t item_defs_count = sizeof(item_defs) / sizeof(item_defs[0]);

const struct item_def *get_item_def(int item_id)
{
  if (item_id > (int)item_defs_count) {
    return &item_defs[0];
  }

  return &item_defs[item_id];
}

// offset: 0x05A2
static struct ammo_entry entry_05A2 {
  .hit_chance = { 55, 50, 45, 40, 30, 20, 10, 5, 5, 0 },
  .damage_min = 6, .damage_max = 15,
  .ammo_item_id = 12, // .22 Clip
  .clip_size = 9, .unknown_10 = 1, .unknown_11 = 0
};

// offset: 0x05B4
static struct ammo_entry entry_05B4 {
  .hit_chance = { 65, 60, 55, 45, 35, 25, 15, 10, 5, 5 },
  .damage_min = 10, .damage_max = 19,
  .ammo_item_id = 14, // .45 Clip (7)
  .clip_size = 7, .unknown_10 = 1, .unknown_11 = 0
};

// offset: 0x05C6
static struct ammo_entry entry_05C6 {
  .hit_chance = { 60, 55, 50, 40, 30, 20, 10, 5, 5, 5 },
  .damage_min = 11, .damage_max = 21,
  .ammo_item_id = 22, // 9mm Clip (13)
  .clip_size = 13, .unknown_10 = 1, .unknown_11 = 0
};

// offset: 0x05D8
static struct ammo_entry entry_05D8 {
  .hit_chance = { 80, 80, 80, 80, 80, 75, 75, 75, 75, 75 },
  .damage_min = 11, .damage_max = 23,
  .ammo_item_id = 20, // 7.62mm Clip (18)
  .clip_size = 18, .unknown_10 = 2, .unknown_11 = 0
};

// offset: 0x05EA
static struct ammo_entry entry_05EA {
  .hit_chance = { 80, 80, 80, 80, 80, 75, 75, 75, 75, 75 },
  .damage_min = 8, .damage_max = 15,
  .ammo_item_id = 19, // 7.62mm Clip (5)
  .clip_size = 5, .unknown_10 = 2, .unknown_11 = 0
};

// offset: 0x05FC
static struct ammo_entry entry_05FC {
  .hit_chance = { 50, 50, 50, 50, 55, 55, 55, 65, 65, 65 },
  .damage_min = 15, .damage_max = 25,
  .ammo_item_id = 16, // .50 Clip
  .clip_size = 5, .unknown_10 = 1, .unknown_11 = 0
};

// offset: 0x060E
static struct ammo_entry entry_060E {
  .hit_chance = { 70, 65, 50, 30, 20, 5, 5, 0, 0, 0 },
  .damage_min = 15, .damage_max = 25,
  .ammo_item_id = 25, // Shotgun Shells
  .clip_size = 6, .unknown_10 = 1, .unknown_11 = 0
};

// offset: 0x0620
static struct ammo_entry entry_0620 {
  .hit_chance = { 55, 55, 45, 45, 45, 45, 45, 45, 40, 40 },
  .damage_min = 14, .damage_max = 23,
  .ammo_item_id = 23, // 9mm Clip (30)
  .clip_size = 30, .unknown_10 = 3, .unknown_11 = 0
};

// offset: 0x0632
static struct ammo_entry entry_0632 {
  .hit_chance = { 55, 55, 45, 45, 45, 45, 45, 45, 40, 40 },
  .damage_min = 14, .damage_max = 23,
  .ammo_item_id = 24, // 9mm Clip (40)
  .clip_size = 40, .unknown_10 = 3, .unknown_11 = 0
};

// offset: 0x0644
static struct ammo_entry entry_0644 {
  .hit_chance = { 55, 55, 45, 45, 45, 45, 45, 45, 40, 40 },
  .damage_min = 14, .damage_max = 23,
  .ammo_item_id = 22, // 9mm Clip (13)
  .clip_size = 13, .unknown_10 = 3, .unknown_11 = 0
};

// offset: 0x0656
static struct ammo_entry entry_0656 {
  .hit_chance = { 50, 50, 40, 40, 40, 40, 40, 40, 30, 30 },
  .damage_min = 14, .damage_max = 23,
  .ammo_item_id = 22, // 9mm Clip (13)
  .clip_size = 13, .unknown_10 = 3, .unknown_11 = 0
};

// offset: 0x0668
static struct ammo_entry entry_0668 {
  .hit_chance = { 50, 50, 40, 40, 40, 40, 40, 40, 30, 30 },
  .damage_min = 14, .damage_max = 23,
  .ammo_item_id = 23, // 9mm Clip (30)
  .clip_size = 30, .unknown_10 = 3, .unknown_11 = 0
};

// offset: 0x067A
static struct ammo_entry entry_067A {
  .hit_chance = { 50, 50, 40, 40, 40, 40, 40, 40, 30, 30 },
  .damage_min = 14, .damage_max = 23,
  .ammo_item_id = 24, // 9mm Clip (40)
  .clip_size = 40, .unknown_10 = 3, .unknown_11 = 0
};

// offset: 0x068C
static struct ammo_entry entry_068C {
  .hit_chance = { 40, 40, 30, 30, 30, 20, 20, 10, 10, 5 },
  .damage_min = 20, .damage_max = 40,
  .ammo_item_id = 26, // Grenade
  .clip_size = 1, .unknown_10 = 1, .unknown_11 = 4
};

// offset: 0x069E
static struct ammo_entry entry_069E {
  .hit_chance = { 40, 40, 30, 30, 30, 20, 20, 10, 10, 5 },
  .damage_min = 20, .damage_max = 40,
  .ammo_item_id = 26, // Grenade
  .clip_size = 1, .unknown_10 = 1, .unknown_11 = 4
};

// offset: 0x06B0
static struct ammo_entry entry_06B0 {
  .hit_chance = { 50, 50, 40, 40, 40, 40, 40, 40, 30, 30 },
  .damage_min = 14, .damage_max = 23,
  .ammo_item_id = 24, // 9mm Clip (40)
  .clip_size = 40, .unknown_10 = 3, .unknown_11 = 0
};

// offset: 0x06C2
static struct ammo_entry entry_06C2 {
  .hit_chance = { 50, 50, 40, 40, 40, 40, 40, 40, 30, 30 },
  .damage_min = 14, .damage_max = 23,
  .ammo_item_id = 23, // 9mm Clip (30)
  .clip_size = 30, .unknown_10 = 3, .unknown_11 = 0
};

// offset: 0x06D4
static struct ammo_entry entry_06D4 {
  .hit_chance = { 50, 50, 40, 40, 40, 40, 40, 40, 30, 30 },
  .damage_min = 14, .damage_max = 23,
  .ammo_item_id = 22, // 9mm Clip (13)
  .clip_size = 13, .unknown_10 = 3, .unknown_11 = 0
};

// offset: 0x06E6
static struct ammo_entry entry_06E6 {
  .hit_chance = { 65, 65, 55, 55, 55, 55, 55, 55, 55, 55 },
  .damage_min = 16, .damage_max = 28,
  .ammo_item_id = 19, // 7.62mm Clip (5)
  .clip_size = 5, .unknown_10 = 3, .unknown_11 = 0
};

// offset: 0x06F8
static struct ammo_entry entry_06F8 {
  .hit_chance = { 65, 65, 55, 55, 55, 55, 55, 55, 55, 55 },
  .damage_min = 16, .damage_max = 28,
  .ammo_item_id = 21, // 7.62mm Clip (30)
  .clip_size = 30, .unknown_10 = 3, .unknown_11 = 0
};

// offset: 0x070A
static struct ammo_entry entry_070A {
  .hit_chance = { 75, 65, 55, 40, 20, 10, 5, 3, 3, 1 },
  .damage_min = 30, .damage_max = 50,
  .ammo_item_id = 26, // Grenade
  .clip_size = 1, .unknown_10 = 1, .unknown_11 = 4
};

// offset: 0x071C
static struct ammo_entry entry_071C {
  .hit_chance = { 75, 65, 55, 76, 20, 10, 5, 3, 3, 1 },
  .damage_min = 40, .damage_max = 60,
  .ammo_item_id = 27, // Plastic Explosives
  .clip_size = 1, .unknown_10 = 1, .unknown_11 = 3
};

// offset: 0x072E
static struct ammo_entry entry_072E {
  .hit_chance = { 75, 65, 55, 40, 20, 10, 5, 3, 3, 1 },
  .damage_min = 20, .damage_max = 40,
  .ammo_item_id = 28, // TNT
  .clip_size = 1, .unknown_10 = 1, .unknown_11 = 2
};

// offset: 0x0740
static struct ammo_entry entry_0740 {
  .hit_chance = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
  .damage_min = 20, .damage_max = 35,
  .ammo_item_id = 31, // Napalm Cannister
  .clip_size = 35, .unknown_10 = 1, .unknown_11 = 3
};

// offset: 0x0752
static struct ammo_entry entry_0752 {
  .hit_chance = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
  .damage_min = 1, .damage_max = 100,
  .ammo_item_id = 32, // Machete
  .clip_size = 1, .unknown_10 = 1, .unknown_11 = 0
};

// offset: 0x0764
static struct ammo_entry entry_0764 {
  .hit_chance = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
  .damage_min = 1, .damage_max = 100,
  .ammo_item_id = 33, // Meat Cleaver
  .clip_size = 1, .unknown_10 = 1, .unknown_11 = 0
};

// offset: 0x0776
static struct ammo_entry entry_0776 {
  .hit_chance = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
  .damage_min = 1, .damage_max = 100,
  .ammo_item_id = 34, // Carving Knife
  .clip_size = 1, .unknown_10 = 1, .unknown_11 = 0
};

// offset: 0x0788
static struct ammo_entry entry_0788 {
  .hit_chance = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
  .damage_min = 1, .damage_max = 100,
  .ammo_item_id = 35, // Cane Knife
  .clip_size = 1, .unknown_10 = 1, .unknown_11 = 0
};

// offset: 0x079A
static struct ammo_entry entry_079A {
  .hit_chance = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
  .damage_min = 1, .damage_max = 100,
  .ammo_item_id = 36, // Scalpel
  .clip_size = 1, .unknown_10 = 1, .unknown_11 = 0
};

// offset: 0x07AC
static struct ammo_entry entry_07AC {
  .hit_chance = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
  .damage_min = 1, .damage_max = 100,
  .ammo_item_id = 37, // Pool Cue
  .clip_size = 1, .unknown_10 = 1, .unknown_11 = 0
};

// offset: 0x07BE
static struct ammo_entry entry_07BE {
  .hit_chance = { 60, 55, 50, 45, 40, 35, 25, 15, 5, 0 },
  .damage_min = 6, .damage_max = 18,
  .ammo_item_id = 13, // .38 Clip
  .clip_size = 6, .unknown_10 = 1, .unknown_11 = 0
};

// offset: 0x07D0
static struct ammo_entry entry_07D0 {
  .hit_chance = { 70, 70, 70, 70, 70, 65, 65, 65, 65, 65 },
  .damage_min = 8, .damage_max = 22,
  .ammo_item_id = 19, // 7.62mm Clip (5)
  .clip_size = 5, .unknown_10 = 1, .unknown_11 = 0
};

// offset: 0x07E2
static struct ammo_entry entry_07E2 {
  .hit_chance = { 65, 65, 55, 55, 55, 55, 55, 55, 55, 55 },
  .damage_min = 9, .damage_max = 24,
  .ammo_item_id = 17, // 5.56mm Clip (20)
  .clip_size = 20, .unknown_10 = 3, .unknown_11 = 0
};

// offset: 0x07F4
static struct ammo_entry entry_07F4 {
  .hit_chance = { 65, 65, 55, 55, 55, 55, 55, 55, 55, 55 },
  .damage_min = 9, .damage_max = 24,
  .ammo_item_id = 18, // 5.56mm Clip (30)
  .clip_size = 30, .unknown_10 = 3, .unknown_11 = 0
};

// offset: 0x0806
static struct ammo_entry entry_0806 {
  .hit_chance = { 45, 45, 35, 35, 35, 35, 35, 35, 30, 30 },
  .damage_min = 12, .damage_max = 22,
  .ammo_item_id = 14, // .45 Clip (7)
  .clip_size = 7, .unknown_10 = 3, .unknown_11 = 0
};

// offset: 0x0818
static struct ammo_entry entry_0818 {
  .hit_chance = { 45, 45, 35, 35, 35, 35, 35, 35, 30, 30 },
  .damage_min = 12, .damage_max = 22,
  .ammo_item_id = 15, // .45 Clip (30)
  .clip_size = 30, .unknown_10 = 3, .unknown_11 = 0
};

// offset: 0x082A
static struct ammo_entry entry_082A {
  .hit_chance = { 55, 55, 45, 45, 45, 45, 45, 45, 35, 35 },
  .damage_min = 14, .damage_max = 23,
  .ammo_item_id = 22, // 9mm Clip (13)
  .clip_size = 13, .unknown_10 = 3, .unknown_11 = 0
};

// offset: 0x083C
static struct ammo_entry entry_083C {
  .hit_chance = { 55, 55, 45, 45, 45, 45, 45, 45, 35, 35 },
  .damage_min = 14, .damage_max = 23,
  .ammo_item_id = 23, // 9mm Clip (30)
  .clip_size = 30, .unknown_10 = 3, .unknown_11 = 0
};

// offset: 0x084E
static struct ammo_entry entry_084E {
  .hit_chance = { 55, 55, 45, 45, 45, 45, 45, 45, 35, 35 },
  .damage_min = 14, .damage_max = 23,
  .ammo_item_id = 24, // 9mm Clip (40)
  .clip_size = 40, .unknown_10 = 3, .unknown_11 = 0
};

// Possible weapons flags
#define WPN_AMMO      0x01      /* needs loaded ammunition */
#define WPN_FLAG_02   0x02      /* has a range even with no rounds */

// KEH: DSEG 0xCFC8
// This comes from the weapons file.
static const struct weapon_type weapon_types[] = {
    { .fire_msg = "pops a shot at", .unknown_14 = 1, .unknown_15 = 0, .unknown_16 = 4,
    .unknown_17 = 0, .flags = 3, .unknown_19 = 50, .unknown_1A = 99, .unknown_1B = { 0, 0, 0 },
    .unknown_1E = 5, .unknown_1F = { 0, 0, 0 }, .unknown_22 = 3,
    .unknown_23 = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .unknown_2E = 5,
    .unknown_2F = { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .ammo_count = 1, .ammo_list_entry = &entry_05A2
  },
  { .fire_msg = "fires a round at", .unknown_14 = 2, .unknown_15 = 0, .unknown_16 = 6,
    .unknown_17 = 0, .flags = 3, .unknown_19 = 50, .unknown_1A = 99, .unknown_1B = { 0, 0, 0 },
    .unknown_1E = 5, .unknown_1F = { 0, 1, 0 }, .unknown_22 = 3,
    .unknown_23 = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .unknown_2E = 5,
    .unknown_2F = { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .ammo_count = 1, .ammo_list_entry = &entry_05B4
  },
  { .fire_msg = "snaps off a shot at", .unknown_14 = 2, .unknown_15 = 0, .unknown_16 = 5,
    .unknown_17 = 0, .flags = 3, .unknown_19 = 50, .unknown_1A = 99, .unknown_1B = { 0, 0, 0 },
    .unknown_1E = 5, .unknown_1F = { 0, 0, 0 }, .unknown_22 = 3,
    .unknown_23 = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .unknown_2E = 5,
    .unknown_2F = { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .ammo_count = 1, .ammo_list_entry = &entry_05C6
  },
  { .fire_msg = "booms a shot at", .unknown_14 = 4, .unknown_15 = 0, .unknown_16 = 8,
    .unknown_17 = 0, .flags = 3, .unknown_19 = 50, .unknown_1A = 98, .unknown_1B = { 0, 0, 0 },
    .unknown_1E = 5, .unknown_1F = { 0, 0, 0 }, .unknown_22 = 3,
    .unknown_23 = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .unknown_2E = 0,
    .unknown_2F = { 5, 0, 0, 0, 0, 0, 0, 0, 0 },
    .ammo_count = 2, .ammo_list_entry = { &entry_05D8, &entry_05EA }
  },
  { .fire_msg = "thunders", .unknown_14 = 4, .unknown_15 = 0, .unknown_16 = 8,
    .unknown_17 = 0, .flags = 3, .unknown_19 = 50, .unknown_1A = 97, .unknown_1B = { 0, 0, 0 },
    .unknown_1E = 5, .unknown_1F = { 0, 0, 0 }, .unknown_22 = 3,
    .unknown_23 = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .unknown_2E = 0,
    .unknown_2F = { 5, 0, 0, 0, 0, 0, 0, 0, 0 },
    .ammo_count = 1, .ammo_list_entry = &entry_05FC
  },
  { .fire_msg = "blasts at", .unknown_14 = 4, .unknown_15 = 0, .unknown_16 = 8,
    .unknown_17 = 0, .flags = 3, .unknown_19 = 50, .unknown_1A = 99, .unknown_1B = { 0, 0, 0 },
    .unknown_1E = 5, .unknown_1F = { 0, 0, 0 }, .unknown_22 = 3,
    .unknown_23 = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .unknown_2E = 0,
    .unknown_2F = { 5, 0, 0, 0, 0, 0, 0, 0, 0 },
    .ammo_count = 1, .ammo_list_entry = &entry_060E
  },
  { .fire_msg = "snaps a shot at", .unknown_14 = 0, .unknown_15 = 0, .unknown_16 = 100,
    .unknown_17 = 0, .flags = 3, .unknown_19 = 50, .unknown_1A = 98, .unknown_1B = { 0, 0, 0 },
    .unknown_1E = 5, .unknown_1F = { 0, 0, 0 }, .unknown_22 = 3,
    .unknown_23 = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .unknown_2E = 0,
    .unknown_2F = { 0, 5, 0, 0, 0, 0, 0, 0, 0 },
    .ammo_count = 3, .ammo_list_entry = { &entry_0620, &entry_0632, &entry_0644 }
  },
  { .fire_msg = "snaps a shot at", .unknown_14 = 0, .unknown_15 = 0, .unknown_16 = 100,
    .unknown_17 = 0, .flags = 3, .unknown_19 = 0, .unknown_1A = 95, .unknown_1B = { 0, 0, 0 },
    .unknown_1E = 5, .unknown_1F = { 0, 0, 0 }, .unknown_22 = 3,
    .unknown_23 = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .unknown_2E = 0,
    .unknown_2F = { 0, 5, 0, 0, 0, 0, 0, 0, 0 },
    .ammo_count = 4, .ammo_list_entry = { &entry_0656, &entry_0668, &entry_067A, &entry_068C }
  },
  { .fire_msg = "launches death at", .unknown_14 = 0, .unknown_15 = 0, .unknown_16 = 100,
    .unknown_17 = 0, .flags = 3, .unknown_19 = 0, .unknown_1A = 95, .unknown_1B = { 0, 0, 0 },
    .unknown_1E = 5, .unknown_1F = { 0, 0, 0 }, .unknown_22 = 3,
    .unknown_23 = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .unknown_2E = 0,
    .unknown_2F = { 0, 5, 0, 0, 0, 0, 0, 0, 0 },
    .ammo_count = 4, .ammo_list_entry = { &entry_069E, &entry_06B0, &entry_06C2, &entry_06D4 }
  },
  { .fire_msg = "snaps a shot at", .unknown_14 = 4, .unknown_15 = 0, .unknown_16 = 8,
    .unknown_17 = 0, .flags = 3, .unknown_19 = 50, .unknown_1A = 98, .unknown_1B = { 0, 0, 0 },
    .unknown_1E = 5, .unknown_1F = { 0, 0, 0 }, .unknown_22 = 3,
    .unknown_23 = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .unknown_2E = 0,
    .unknown_2F = { 0, 5, 0, 0, 0, 0, 0, 0, 0 },
    .ammo_count = 2, .ammo_list_entry = { &entry_06E6, &entry_06F8 }
  },
  { .fire_msg = "chucks death at", .unknown_14 = 0, .unknown_15 = 116, .unknown_16 = 40,
    .unknown_17 = 0, .flags = 2, .unknown_19 = 50, .unknown_1A = 94, .unknown_1B = { 0, 0, 0 },
    .unknown_1E = 5, .unknown_1F = { 0, 0, 0 }, .unknown_22 = 3,
    .unknown_23 = { 0, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0 },
    .unknown_2E = 0,
    .unknown_2F = { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .ammo_count = 1, .ammo_list_entry = &entry_070A
  },
  { .fire_msg = "tosses death at", .unknown_14 = 30, .unknown_15 = 0, .unknown_16 = 50,
    .unknown_17 = 0, .flags = 2, .unknown_19 = 50, .unknown_1A = 94, .unknown_1B = { 0, 0, 0 },
    .unknown_1E = 5, .unknown_1F = { 0, 0, 0 }, .unknown_22 = 3,
    .unknown_23 = { 0, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0 },
    .unknown_2E = 0,
    .unknown_2F = { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .ammo_count = 1, .ammo_list_entry = &entry_071C
  },
  { .fire_msg = "hurls death at", .unknown_14 = 10, .unknown_15 = 0, .unknown_16 = 30,
    .unknown_17 = 0, .flags = 2, .unknown_19 = 50, .unknown_1A = 97, .unknown_1B = { 0, 0, 0 },
    .unknown_1E = 5, .unknown_1F = { 0, 0, 0 }, .unknown_22 = 3,
    .unknown_23 = { 0, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0 },
    .unknown_2E = 0,
    .unknown_2F = { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .ammo_count = 1, .ammo_list_entry = &entry_072E
  },
  { .fire_msg = "blasts flame at", .unknown_14 = 0, .unknown_15 = 0, .unknown_16 = 100,
    .unknown_17 = 0, .flags = 3, .unknown_19 = 0, .unknown_1A = 96, .unknown_1B = { 0, 0, 0 },
    .unknown_1E = 5, .unknown_1F = { 0, 0, 0 }, .unknown_22 = 3,
    .unknown_23 = { 0, 0, 0, 0, 0, 0, 0, 0, 5, 0, 0 },
    .unknown_2E = 0,
    .unknown_2F = { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .ammo_count = 1, .ammo_list_entry = &entry_0740
  },
  { .fire_msg = "slashes at", .unknown_14 = 10, .unknown_15 = 0, .unknown_16 = 18,
    .unknown_17 = 0, .flags = 0, .unknown_19 = 65, .unknown_1A = 99, .unknown_1B = { 0, 3, 0 },
    .unknown_1E = 5, .unknown_1F = { 0, 0, 0 }, .unknown_22 = 1,
    .unknown_23 = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5 },
    .unknown_2E = 0,
    .unknown_2F = { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .ammo_count = 1, .ammo_list_entry = &entry_0752
  },
  { .fire_msg = "chops at", .unknown_14 = 7, .unknown_15 = 0, .unknown_16 = 15,
    .unknown_17 = 0, .flags = 0, .unknown_19 = 60, .unknown_1A = 99, .unknown_1B = { 0, 3, 0 },
    .unknown_1E = 5, .unknown_1F = { 0, 0, 0 }, .unknown_22 = 0,
    .unknown_23 = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5 },
    .unknown_2E = 0,
    .unknown_2F = { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .ammo_count = 1, .ammo_list_entry = &entry_0764
  },
  { .fire_msg = "slices at", .unknown_14 = 6, .unknown_15 = 0, .unknown_16 = 13,
    .unknown_17 = 0, .flags = 0, .unknown_19 = 55, .unknown_1A = 96, .unknown_1B = { 0, 3, 0 },
    .unknown_1E = 5, .unknown_1F = { 0, 0, 0 }, .unknown_22 = 0,
    .unknown_23 = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5 },
    .unknown_2E = 0,
    .unknown_2F = { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .ammo_count = 1, .ammo_list_entry = &entry_0776
  },
  { .fire_msg = "chops at", .unknown_14 = 7, .unknown_15 = 0, .unknown_16 = 15,
    .unknown_17 = 0, .flags = 0, .unknown_19 = 55, .unknown_1A = 99, .unknown_1B = { 32, 3, 0 },
    .unknown_1E = 5, .unknown_1F = { 0, 0, 0 }, .unknown_22 = 0,
    .unknown_23 = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5 },
    .unknown_2E = 0,
    .unknown_2F = { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .ammo_count = 1, .ammo_list_entry = &entry_0788
  },
  { .fire_msg = "gingerly swipes at", .unknown_14 = 9, .unknown_15 = 0, .unknown_16 = 20,
    .unknown_17 = 0, .flags = 0, .unknown_19 = 35, .unknown_1A = 90, .unknown_1B = { 30, 0, 0 },
    .unknown_1E = 5, .unknown_1F = { 0, 0, 0 }, .unknown_22 = 3,
    .unknown_23 = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 5 },
    .unknown_2E = 0,
    .unknown_2F = { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .ammo_count = 1, .ammo_list_entry = &entry_079A
  },
  { .fire_msg = "bashes", .unknown_14 = 3, .unknown_15 = 0, .unknown_16 = 10,
    .unknown_17 = 0, .flags = 0, .unknown_19 = 65, .unknown_1A = 85, .unknown_1B = { 4, 3, 0 },
    .unknown_1E = 5, .unknown_1F = { 0, 0, 0 }, .unknown_22 = 0,
    .unknown_23 = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 5, 0 },
    .unknown_2E = 0,
    .unknown_2F = { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .ammo_count = 1, .ammo_list_entry = &entry_07AC
  },
  { .fire_msg = "snaps a shot off at", .unknown_14 = 2, .unknown_15 = 0, .unknown_16 = 4,
    .unknown_17 = 0, .flags = 3, .unknown_19 = 50, .unknown_1A = 99, .unknown_1B = { 98, 0, 0 },
    .unknown_1E = 5, .unknown_1F = { 0, 0, 0 }, .unknown_22 = 3,
    .unknown_23 = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .unknown_2E = 5,
    .unknown_2F = { 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .ammo_count = 1, .ammo_list_entry = &entry_07BE
  },
  { .fire_msg = "fires at", .unknown_14 = 4, .unknown_15 = 0, .unknown_16 = 8,
    .unknown_17 = 0, .flags = 3, .unknown_19 = 50, .unknown_1A = 99, .unknown_1B = { 30, 0, 0 },
    .unknown_1E = 5, .unknown_1F = { 0, 0, 0 }, .unknown_22 = 3,
    .unknown_23 = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .unknown_2E = 0,
    .unknown_2F = { 5, 0, 0, 0, 0, 0, 0, 0, 0 },
    .ammo_count = 1, .ammo_list_entry = &entry_07D0
  },
  { .fire_msg = "snaps off a shot at", .unknown_14 = 4, .unknown_15 = 0, .unknown_16 = 8,
    .unknown_17 = 0, .flags = 3, .unknown_19 = 50, .unknown_1A = 98, .unknown_1B = { 4, 0, 0 },
    .unknown_1E = 5, .unknown_1F = { 0, 0, 0 }, .unknown_22 = 3,
    .unknown_23 = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .unknown_2E = 0,
    .unknown_2F = { 0, 5, 0, 0, 0, 0, 0, 0, 0 },
    .ammo_count = 2, .ammo_list_entry = { &entry_07E2, &entry_07F4 }
  },
  { .fire_msg = "snaps off a shot at", .unknown_14 = 3, .unknown_15 = 0, .unknown_16 = 6,
    .unknown_17 = 0, .flags = 3, .unknown_19 = 50, .unknown_1A = 98, .unknown_1B = { 112, 0, 0 },
    .unknown_1E = 5, .unknown_1F = { 0, 0, 0 }, .unknown_22 = 3,
    .unknown_23 = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    .unknown_2E = 0,
    .unknown_2F = { 0, 5, 0, 0, 0, 0, 0, 0, 0 },
    .ammo_count = 5, .ammo_list_entry = { &entry_0806, &entry_0818, &entry_082A, &entry_083C, &entry_084E  }
  }
};

const size_t weapon_types_count = sizeof(weapon_types) / sizeof(weapon_types[0]);

const struct weapon_type *get_weapon_type(int item_id)
{
  if (item_id > (int)weapon_types_count) {
    return &weapon_types[0];
  }

  return &weapon_types[item_id];
}

// farthest band with any chance to hit
static int max_band(const struct ammo_entry *ammo)
{
  // Work backwards
  for (int i = 9; i > 0; i--) {
    if (ammo->hit_chance[i] != 0) {
      return i;
    }
  }
  return 0;
}

// band with the best chance to hit; ties go to the farther one,
// except that the preferred band wins any tie for best
static int best_band(const struct ammo_entry *ammo, int preferred)
{
  int best = 0;
  for (int i = 1; i < 10; i++) {
    if (ammo->hit_chance[i] >= ammo->hit_chance[best]) {
      best = i;
    }
  }

  if (ammo->hit_chance[preferred] == ammo->hit_chance[best]) {
    best = preferred;
  }
  return best;
}

// KEH: seg001:0000 (sub_10000)
int weapon_range(uint8_t item_id, int16_t ammo_idx,
                 int16_t rounds, int16_t preferred, bool want_max)
{
  const struct item_def *item = get_item_def(item_id);
  const struct weapon_type *wt = get_weapon_type(item->weapon_type);

  const bool uses_ammo = wt->flags & WPN_AMMO;

  // Weapon has no range without rounds and doesn't have any ammo and can't fire
  // Default to a range of 1.
  if (!(wt->flags & WPN_FLAG_02) && !(uses_ammo && rounds > 0)) {
    return 1;
  }

  if (!uses_ammo) {
    ammo_idx = 0;
  }

  const struct ammo_entry *ammo = wt->ammo_list_entry[ammo_idx];

  return (want_max ? max_band(ammo) : best_band(ammo, preferred)) + 1;
}
