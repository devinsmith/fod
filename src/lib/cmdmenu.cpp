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

#include <ctype.h>
#include <stdio.h>
#include <string.h>

#include "anim.h"
#include "cmdmenu.h"
#include "cursor.h"
#include "game.h"
#include "item.h"
#include "level.h"
#include "platform.h"
#include "random.h"
#include "resource.h"
#include "script.h"
#include "skill.h"
#include "ui.h"

// Border drawing sub-routines.
static void sub_DAB0();

// KEH DSEG:0x12D80 - UI flag (set to 8 during header print, then reset to 0)
static uint16_t word_12D80 = 0;

// KEH: DSEG:0xD201
static int8_t target_dir;
// KEH: DSEG:0xD1E3
static int8_t target_x;
// KEH: DSEG:0xD1E8
static int8_t target_y;

// KEH: DSEG:0x1DC
struct delta_pt { int8_t dx, dy; };
struct delta_pt dir_delta[6] = {
  {  0,  0 },   // unused?
  {  0, -1 },   // 1: up
  {  0,  1 },   // 2: down
  {  1,  0 },   // 3: right
  { -1,  0 },   // 4: left
  {  0,  0 },   // 5: "here" (space), target = party's own cell
};

// KEH: DSEG:0x01D0 - condition status name table (string pointers)
static const char *condition_names[] = {
  NULL,
  "Wounded",
  "S. Wounded",
  "Cr. Wounded",
  "Near Death",
  "Dead",
};

// KEH: DSEG: 0xCDC0 (could also be 0x3240)
// We don't know how big this is.
static uint16_t item_entry_table[100];

// KEH: DSEG:0x15F8/0x15F9/0x15FA - skill display tables
// Each entry: { x_coord, y_coord, skill_name_string }
static const struct {
  uint8_t x;
  uint8_t y;
  const char *name;
} skill_display[7] = {
  { 1,  9,  "ST:" },
  { 17, 9,  "IQ:" },
  { 1,  10, "DX:" },
  { 9,  10, "WP:" },
  { 17, 10, "AP:" },
  { 1,  11, "CH:" },
  { 17, 11, "LK:" },
};

// FOD: DSEG:0x029C
// KEH: DSEG:0x1A4C
extern struct ui_region *active_region;

// KEH: DSEG:0x1B2C - character status display region used by sub_C68D
static struct ui_region region_1B2C = {
  1, // Initial X cursor position
  1, // Initial Y cursor position
  0x17, // Max X cursor position
  0x0D, // Max Y cursor position
  1, // Cursor index x
  1, // Cursor index y
  { 4, 8, 0x5C, 0x68 },
  0,
  NULL,
  0,
  NULL
};

// KEH: DSEG: 0x1B64
static struct ui_region region_1B64 = {
  1, // Initial X cursor position
  0x0E, // Initial Y cursor position.
  0x17, // Max X cursor position
  0x17, // Max Y cursor position.
  1,    // Cursor index x
  0x0E, // Cursor index y,
  { 4, 0x70, 0x5C, 0x50 },
  0,
  NULL,
  0,
  NULL
};

// KEH: DSEG: 0x1B80
static struct ui_region region_1B80 = {
  0x19,
  1,
  0x26,
  0x0B,
  0x19,
  0x01,
  { 0x64, 0x08, 0x38, 0x58 },
  0,
  NULL,
  0,
  NULL
};

// KEH: DSEG: 0x1B9C
static struct ui_region region_1B9C = {
  0x19,
  0x0D,
  0x26,
  0x17,
  0x19,
  0x0D,
  { 0x64, 0x68, 0x38, 0x58 },
  0,
  NULL,
  0,
  NULL
};

// KEH: DSEG: 0x1CB4
static struct ui_region region_1CB4 = {
  0, // initial X cursor position - 0x00
  0, // initial Y cursor position - 0x02
  0x27, // max_x_cursor_position - 0x04
  0x18, // max_y_cursor_pos - 0x06
  0, // cursor_index_x - 0x08
  0, // cursor_index_y - 0x0A
  { 0, 0, 0xA0, 0xC8 }, // Rect offset 0x0C - 0x12
  0, // line_number 0x14
  sub_DAB0, // offset 16
  0, // data_24 0x18
  NULL // 0x1A
};

enum panel { PANEL_STATS = 0, PANEL_ACTIVE = 1, PANEL_PASSIVE = 2 };
enum menu_state { MENU_RUN, MENU_CANCEL, MENU_RETURN };

struct cmd_menu {
  uint16_t player_idx; // The 0 based index of the player being worked on.
  bool flag;  // Unknown
  bool no_confirm; // Unknown
  struct player_rec *player; // Selected player
  uint16_t scroll;
  uint16_t total;
  uint16_t page_count;
  uint16_t active_state;
  uint16_t passive_state;
  enum panel mode; // The mode the panel is in, see enum panel.
  enum menu_state state;
  int result;
};

static void ammo_menu_row(uint16_t row_number, uint16_t item_index, void *ud)
{
  char buf[40];
  player_rec *p = static_cast<struct player_rec *>(ud);

  uint16_t slot = item_entry_table[item_index];
  const struct item_def *def = get_item_def(p->items[slot].item_id);

  snprintf(buf, sizeof(buf), "%1d> %-17.17s", row_number, def->name);
  ui_region_print_str(buf, 0, row_number + 1);
}

#define SELECT_AMMO_NONE      (-2)      /* 0xFFFE: nothing in inventory fits */
#define SELECT_AMMO_CANCELLED (-1)      /* 0xFFFF: menu dismissed */

// KEH: seg000:0x1D6A
static int select_ammo(int player_idx, uint16_t item_slot, struct ui_region *region, bool flag)
{
  player_rec *p = &g_game_state.players[player_idx];
  uint8_t item_id = p->items[item_slot].item_id;
  const struct item_def *weapon_def = get_item_def(item_id);
  const struct weapon_type *wt = get_weapon_type(weapon_def->weapon_type);
  int n_found = 0;

  printf("%s: unimplemented Selecting ammo for: %s\n", __func__, weapon_def->name);

  // For each ammo type that a weapon accepts, offer the first matching inventory item
  for (uint16_t ac = 0; ac < wt->ammo_count; ac++) {
    struct ammo_entry *ae = wt->ammo_list_entry[ac];

    for (uint16_t i = 0; i < p->inventory_count; i++) {
      if (ae->ammo_item_id == p->items[i].item_id) {
        p->items[i].ammo_type = (uint8_t)ac;
        p->items[i].ammo_count = ae->clip_size;
        item_entry_table[n_found++] = i;
        break;
      }
    }
  }

  if (n_found <= 0) {
    return SELECT_AMMO_NONE;
  }

  if (n_found == 1) {
    return item_entry_table[0]; // Only one candidate, skip the menu
  }

  if (active_region != region) {
    ui_region_set_active(region, true);
  } else {
    ui_active_region_clear();
  }

  if (flag) {
    sub_2A34(true);
  }

  uint16_t sel_state = 0;

  int choice = ui_scroll_list_menu(p, n_found, &sel_state, "Load Which Ammo?", ammo_menu_row, false);

  if (flag) {
    sub_2A34(false);
    sub_47D8(true, false);
  }

  return (choice < 0) ? SELECT_AMMO_CANCELLED : item_entry_table[choice];
}

// KEH: seg000:0x1FA6
static bool prompt_fix_jammed_weapon()
{
  char_cursor c = {
    .base = "This weapon is jammed. \r\rDo you wish to fix it?",
  };

  return str_table_prompt_yn(0, &c);
}

// KEH: seg000:0x6DD4
// Unjam weapon?
static void unjam_weapon(int player_idx, bool flag)
{
  player_rec *p = &g_game_state.players[player_idx];
  uint8_t slot = p->cmd_arg; // Current item slot
  uint8_t item_id = p->items[slot].item_id;

  bool skill_up = false;

  /* chance = skill * 20, capped at 100 (%) */
  uint16_t chance = p->skills[SKILL_GUNSMITH] * 20;
  if (chance > 100) {
    chance = 100;
  }

  bool success = chance >= game_random_range(1, 100);
  const char *pronoun = get_possessive_pronoun(p->gender);
  const char *item_name = get_item_def(item_id)->name;

  char buffer[128];

  if (success) {
    p->items[slot].props[0] &= 0xFE; // Clear "jammed" bit
    snprintf(buffer, sizeof(buffer), "%s successfully unjams %s %s.\r\r",
        p->name, pronoun, item_name);
    skill_up = skill_use_check(player_idx, SKILL_GUNSMITH);
  } else {
    snprintf(buffer, sizeof(buffer), "%s trashes %s %s while trying to fix it...",
        p->name, pronoun, item_name);
    inv_remove_or_set_item(player_idx, slot, 0xFF); // destroy item
  }

  if (flag) {
    /* inline mode: no clear, no wait */
    if (skill_up) {
      skill_up_message(p, SKILL_GUNSMITH, true);
    } else {
      ui_region_print_str(buffer, -1, -1);
    }
  } else {
    /* standalone mode: clear, print, wait for key */
    ui_active_region_clear();
    if (skill_up) {
      skill_up_message(p, SKILL_GUNSMITH, true);
    } else {
      ui_region_print_str(buffer, 0, 1);
    }
    ui_region_refresh_active();
    sys_readkey(); // Wait for key?
  }
}

static bool sub_CB58(int player_num)
{
  // Player has at least one health point?
  struct player_rec *current_player = &g_game_state.players[player_num];
  if (current_player->condition >= 1) {
    return true;
  }

  print_incapacitated(player_num, 1);
  return false;
}

// KEH: seg000:BF55
static void draw_player_name(uint16_t row_number, uint16_t item_index, void *ud)
{
  (void)ud;

  char buf[46];
  struct player_rec *p = &g_game_state.players[item_index];

  snprintf(buf, sizeof(buf), "F%1d> %-19.19s", row_number, p->name);
  ui_region_print_str(buf, 0, row_number + 2);
}

// KEH: seg000:13A1
static void draw_trade_player_name(uint16_t row_number, uint16_t item_index, void *ud)
{
  (void)ud;

  char buf[42];
  uint16_t player_index = item_entry_table[item_index];
  struct player_rec *player = &g_game_state.players[player_index];

  snprintf(buf, sizeof(buf), "F%1d> %-17.17s", row_number, player->name);
  ui_region_print_str(buf, 0, row_number + 2);
}

// KEH: seg000:0xC42B
static void ingest_item(uint16_t player_idx, bool ingest_flag, uint16_t item_slot)
{
  struct player_rec *p = &g_game_state.players[player_idx];
  bool done = false;
  char msg_buf[256];

  ui_region_set_active(&popup_region, true);
  ui_region_refresh_active();

  while (!done) {
    ui_draw_scroll_list_page(p, 0, g_game_state.party_size,
        "Who will ingest this?", draw_player_name, false, true);

    int sel = ui_pick_party_member();
    if (sel == -1) {
      break;
    }

    if (sel < 0) {
      continue;
    }

    player_rec *target = &g_game_state.players[sel];
    if (!sub_CB58(sel)) {
      // Player not healthy/alive.
      continue;
    }

    // Remove the user's inventory, not the target's
    inv_remove_or_set_item(player_idx, item_slot, 0xFF);

    if (ingest_flag) {
      target->unknown_57 = 0x18; // Player drunk?
      snprintf(msg_buf, sizeof(msg_buf),
          "%s, although plagued by pink elephants, will not be bothered by any mutations for 2 days.",
          target->name);
    } else {
      snprintf(msg_buf, sizeof(msg_buf), "%s will not be bothered by any mutations for 2 days.",
          target->name);
    }
    ui_display_msg(msg_buf);

    if (target->affliction & 0x80) {
      target->attributes[9] = 0x30;
      target->mutation_free_until_day = (g_game_state.day_of_week + 2) % 7; // 0x55
      target->mutation_free_until_hour = g_game_state.hour;
    }
    target->unknown_53 = 0;

    done = true;
  }
}

// KEH: seg000:0x1FB7
static uint8_t inventory_action_menu(uint16_t player_idx, uint16_t item_slot,
    bool in_combat)
{
  char buffer[64];
  int ingest = 0;
  int slot_idx;
  int choice;
  uint16_t target;
  uint16_t scroll_state = 0;

  struct player_rec *player /* var_1A */ = &g_game_state.players[player_idx];
  struct item_rec *item = &player->items[item_slot];

  const struct item_def *item_def = get_item_def(item->item_id);

  bool can_take_action = in_combat ? player_has_willpower(player)
    : (player->condition > 0);

  for (;;) {
    // Build the menu
    player->selected_item = item->item_id;

    int n_targets = 0;
    bool is_equipped = false, can_equip = false, is_ranged = false;
    int ammo_choice;

    ui_region_set_active(&popup_region, true);
    snprintf(buffer, sizeof(buffer), "Do what with your\r%s:\r\r",
        item_def->name);
    ui_region_print_str(buffer, 0, 0);

    if (can_take_action) {
      if (!in_combat || !(item_def->flags & ITEM_WEAPON) || player->equipped_weapon == item_slot) {
        ui_region_print_str("U)se\r", 0, -1);
      }
      if (!in_combat) {
        if (!(item_def->flags & (ITEM_WEAPON | ITEM_ARMOR))) {
          ingest = (item_def->flags & 0x0C) >> 2;
        }
        if (ingest > 0) {
          ui_region_print_str("I)ngest\r", 0, -1);
        }
      }
      ui_region_print_str("D)rop\r", 0, -1);
    }

    for (uint16_t i = 0; i < g_game_state.party_size; i++) {
      if (i != player_idx && g_game_state.players[i].condition > 0) {
        item_entry_table[n_targets++] = i;
      }
    }
    if (n_targets > 0) {
      ui_region_print_str("T)rade\r", 0, -1);
    }

    if (can_take_action) {
      // 0x214A
      if (item_def->flags & ITEM_WEAPON) {
        if (!in_combat) {
          ui_region_print_str("E)quip-unequip weapon\r", 0, -1);
          if (player->equipped_weapon == item_slot) is_equipped = true;
          else                                 can_equip = true;
        }
        const struct weapon_type *wt = get_weapon_type(item_def->weapon_type);
        is_ranged = wt->flags & 1;
      } else if (!in_combat && (item_def->flags & ITEM_ARMOR)) {
        ui_region_print_str("E)quip-unequip armor\r", 0, -1);
        for (int j = 0; j < 3; j++) {
          if (player->equipped_armor[j] == item_slot) { slot_idx = j; is_equipped = true; break; }
        }
        can_equip = !is_equipped;
        if (can_equip) slot_idx = (item_def->flags & 0x0C) >> 2;
      }
      if (!in_combat && is_ranged) {
        ui_region_print_str("L)oad/unjam", 0, -1);
      }
    }

    // 0x222C
    ui_region_refresh_active();
    int key = (int8_t)sys_readkey();
    if ((uint8_t)key == KEY_ESC) return 0;

    switch (key) {
    case 'U': // Use
      if (!can_take_action) continue;
      if (item->props[0] & 1) {
        if (!prompt_fix_jammed_weapon()) continue;
        if (!in_combat) { unjam_weapon(player_idx, 0); continue; }
        player->cmd_type = 6;
        return 1;
      }
      if (is_ranged && item->ammo_count == 0) {
        ui_display_msg_pos("This weapon is empty.", 0, 1);
        continue;
      }
      player->cmd_type = 0x0B;
      return 1;
      break;
    case 'I': // Ingest
      if (ingest <= 0) {
        continue;
      }
      ingest_item(player_idx, ingest, item_slot);
      return 0;
      break;
    case 'D': // Drop
      if (!can_take_action) continue;
      if (!in_combat) {
        inv_remove_or_set_item(player_idx, item_slot, 0xFF);
      } else {
        player->cmd_type = 0x0D;
      }
      return in_combat;
      break;
    case 'T': // Trade
      if (n_targets <= 0) continue;
      snprintf(buffer, sizeof(buffer), "Who will take your\r%-1.19s?",
          item_def->name);
      choice = ui_scroll_list_menu(player, n_targets, &scroll_state, buffer, draw_trade_player_name, false);
      if (!handle_fkeys(choice + 'F', &target, 1, 0, 1)) continue;
      if (target == player_idx) continue; // no trade with yourself.
      if (!sub_CB58(target)) continue;
      if (!inv_give_item(player_idx, target, item_slot, true)) continue; // dry run
      if (in_combat) {
        player->cmd_type = 0x0C;
        player->cmd_target = (uint8_t)target;
      } else {
        inv_give_item(player_idx, target, item_slot, false); // just do it!
      }
      return in_combat;
      break;
    case 'E': // Equip/Unequip
      // 0x2405
      if (!can_equip && !is_equipped) continue;
      if (item_def->flags & ITEM_WEAPON) {
        player->equipped_weapon = can_equip ? item_slot : 0xFF;
      } else {
        player->equipped_armor[slot_idx] = can_equip ? item_slot : 0xFF;
      }
      if (can_equip) {
        item_apply_effect(player, item_def, true);
      }
      return 0;
      break;
    case 'L': // Load / Unload
      if (in_combat) continue;
      if (!is_ranged) continue;
      if (item->props[0] & 1) { // Jammed?
        if (!prompt_fix_jammed_weapon()) continue;
        unjam_weapon(player_idx, false);
        return 0;
      }

      ammo_choice = select_ammo(player_idx, item_slot, active_region, 0);
      if (ammo_choice >= 0) {
        player->items[item_slot].ammo_type = player->items[ammo_choice].ammo_type;
        player->items[item_slot].ammo_count = player->items[ammo_choice].ammo_count;
        inv_remove_or_set_item(player_idx, ammo_choice, 0xFF);
      } else if (ammo_choice == -2) {
        ui_display_msg_pos("You have no ammo for\rthis Weapon.", 0, 1);
      }
      return 0;
      break;
    }
  }

  return 0;
}

// KEH: seg000:C5F4
static void sub_C5F4(struct player_rec *player_ptr, bool flag)
{
  char buffer[49];
  ui_region_set_active(&region_1B2C, false);

  snprintf(buffer, sizeof(buffer), "%s", player_ptr->name);
  if (flag) {
    ui_set_inverse(true);
  }

  // Calculate centered X position for the string
  // Original: (strlen(str_buffer) - 0x19) negated then divided by 2
  // This centers the string within a 0x19 (25) character wide region
  size_t len = strlen(buffer);
  int16_t x_pos;

  if (len > 0x19) {
    // If string is longer than 25 chars, position at 0 (left edge)
    x_pos = 0;
  } else {
    // Center it: (25 - len) / 2
    x_pos = (0x19 - (int16_t)len) / 2;
  }

  ui_region_print_str(buffer, x_pos, 0);

  // Clear the flag
  ui_set_inverse(false);
}

// KEH: DSEG: 0xC64A
static void write_affliction(char *buffer, size_t sz, struct player_rec *player_ptr, uint16_t arg2)
{
  if (player_ptr->affliction != 0) {
    printf("%s: TODO: Player is afflicted (%d) (%d)\n", __func__, arg2, player_ptr->affliction);
  }
  snprintf(buffer, sz, "Cond: Unafflicted");
}

// KEH: seg000:C68D
static void sub_C68D(struct player_rec *player_ptr, bool flag)
{
  uint16_t var_4;
  char buffer[128];

  uint16_t armor_class = player_armor_class(player_ptr);

  ui_region_set_active(&region_1B2C, false);
  ui_active_region_clear();

  sub_C5F4(player_ptr, flag);

  snprintf(buffer, sizeof(buffer), "Rank: %u", player_ptr->rank);

  ui_region_print_str(buffer, 0, 1);

  write_affliction(buffer, sizeof(buffer), player_ptr, 0);
  ui_region_print_str(buffer, 0, 2);

  if (player_ptr->affliction != 0) {
    ui_region_print_str("(V)iew", 0x10, 2);
  }

  var_4 = get_player_condition_status(player_ptr);
  if (var_4 == 0) {
    snprintf(buffer, sizeof(buffer), " Con: %3u  MaxCon:  %3u",
        player_ptr->condition, player_ptr->max_condition);
  } else {
    snprintf(buffer, sizeof(buffer), " Con: %3s  MaxCon:  %3u",
             condition_names[var_4], player_ptr->max_condition);
  }
  ui_region_print_str(buffer, 0, 3);

  snprintf(buffer, sizeof(buffer), "  AC %3u", armor_class);
  ui_region_print_str(buffer, 0, 4);

  if (player_ptr->equipped_weapon == 0xFF) {
    snprintf(buffer, sizeof(buffer), "Weap: Hands");
  } else {
    struct item_rec *item = &player_ptr->items[player_ptr->equipped_weapon];
    const struct item_def *item_def = get_item_def(item->item_id);

    snprintf(buffer, sizeof(buffer), "Weap: %s", item_def->name);
  }
  ui_region_print_str(buffer, 0, 5);

  word_12D80 = 8;
  ui_region_print_str("Attributes", 6, 7);
  word_12D80 = 0;

  // C7F9
  for (int i = 0; i < 7; i++) {
    snprintf(buffer, sizeof(buffer), "%3s%2u",
             skill_display[i].name, player_ptr->attributes[i]);
    ui_region_print_str(buffer,
                        skill_display[i].x,
                        skill_display[i].y);
  }
}

// KEH: seg001:0182
static bool is_item_equipped(struct player_rec *player, uint16_t item_id)
{
  if (player->equipped_weapon == item_id) {
    return true;
  }

  for (int i = 0; i < 3; i++) {
    if (player->equipped_armor[i] == item_id) {
      return true;
    }
  }

  return false;
}

// KEH: seg000:13E4
static void draw_inventory_row(uint16_t row_number, uint16_t item_index, void *ud)
{
  char buf[46];
  struct player_rec *player = static_cast<struct player_rec *>(ud);
  uint16_t item_id = item_entry_table[item_index];
  bool is_equipped = is_item_equipped(player, item_id);
  char marker = is_equipped ? '*': ' ';

  snprintf(buf, sizeof(buf), "%d>%c", row_number, marker);
  ui_region_print_str(buf, 0, row_number + 1);

  /* 6-byte records starting at player_ptr+0x60 */
  struct item_rec *item = &player->items[item_id];

  if (item->flags & 1) {
    ui_set_inverse(true);
  }

  ui_region_print_str(get_item_def(item->item_id)->name, -1, -1);

  ui_set_inverse(false);
}

// KEH: seg000:C990
static uint16_t draw_inventory_list(struct player_rec *player_ptr, uint16_t *scroll_offset,
                          uint16_t *max_count)
{
  ui_region_set_active(&region_1B64, false);
  // Handle inventory?

  // ?
  for (int i = 0; i < player_ptr->inventory_count; i++) {
    item_entry_table[i] = i;
  }
  *max_count = player_ptr->inventory_count;

  /*
      if (*scroll_offset == *max_count && *max_count > 0)
        *scroll_offset -= 8;
        */

  return ui_draw_scroll_list_page(player_ptr, *scroll_offset, *max_count,
      "Inventory Items", draw_inventory_row, false, 0);
}

// KEH: seg000:C53E
static void draw_active_skill_row(uint16_t row_number, uint16_t item_index, void *ud)
{
  char buf[42];
  uint16_t skill_index = item_entry_table[item_index];
  struct player_rec *player = static_cast<struct player_rec *>(ud);

  const struct skill_def *sd = get_skill_def(skill_index);
  const char *skill_name = sd->name;

  snprintf(buf, sizeof(buf), "%1d>%2d %-.9s", row_number, player->skills[skill_index], skill_name);
  ui_region_print_str(buf, 0, row_number + 1);
}

// KEH: seg000:C53E
static void draw_passive_skill_row(uint16_t row_number, uint16_t item_index, void *ud)
{
  char buf[42];
  uint16_t skill_index = item_entry_table[item_index];
  struct player_rec *player = static_cast<struct player_rec *>(ud);

  const struct skill_def *sd = get_skill_def(skill_index + PASSIVE_SKILL_BASE);
  const char *skill_name = sd->name;

  snprintf(buf, sizeof(buf), "%1d>%2d %-.9s", row_number, player->skills[skill_index + PASSIVE_SKILL_BASE], skill_name);
  ui_region_print_str(buf, 0, row_number + 1);
}

// KEH: seg000:C84A
static int draw_active_skills(int player_num, uint16_t *counter, bool handle_input, uint16_t arg3)
{
  uint16_t var_2;

  ui_region_set_active(&region_1B80, false);

  struct player_rec *player /* var_6 */ = &g_game_state.players[player_num];

  var_2 = 0;

  // Build a list of active skill indexes.
  // This shouldn't go more than 16, since player->active_skills is limited
  // to 16 skills.
  for (uint16_t i = 0; i < 16; i++) {
    if (player->skills[i] != 0) {
      item_entry_table[var_2++] = i;
    }
  }

  if (handle_input) {
    return ui_scroll_list_menu(player, var_2, counter, "Active", draw_active_skill_row, true);
  }

  ui_draw_scroll_list_page(
        player,
        *counter,
        var_2,
        "Active",
        draw_active_skill_row,
        arg3,
        false);

  return -1;
}

// KEH: seg000:C8ED
static int draw_passive_skills(int player_num, uint16_t *counter, bool handle_input,
                          uint16_t arg3)
{
  uint16_t var_2;

  ui_region_set_active(&region_1B9C, false);

  struct player_rec *player /* var_6 */ = &g_game_state.players[player_num];

  var_2 = 0;

  // Build a list of passive skill indexes.
  // This shouldn't go more than 16, since player->passive_skills is limited
  // to 16 skills.
  for (uint16_t i = 0; i < 16; i++) {
    if (player->skills[PASSIVE_SKILL_BASE + i] != 0) {
      item_entry_table[var_2++] = i;
    }
  }

  if (handle_input) {
    return ui_scroll_list_menu(player, var_2, counter, "Passive", draw_passive_skill_row, true);
  }

  ui_draw_scroll_list_page(
        player,
        *counter,
        var_2,
        "Passive",
        draw_passive_skill_row,
        arg3,
        false);

  return -1;
}

// KEH: seg000:C052
static uint8_t use_medic_skill(uint16_t arg0, bool interactive, uint16_t arg2)
{
  if (interactive) {
    ui_region_set_active(&popup_region, 1);
    ui_region_refresh_active();
  }

  // Pick the target.
  printf("%s: unimplemented\n", __func__);
  return 0;
}


static void sub_CA0B(struct player_rec *player_ptr)
{
  printf("%s: unimplemented\n", __func__);
}

// KEH: seg000:0A87
static int sub_A87(uint16_t xpos, uint16_t ypos)
{
  int dir = -1;
  uint16_t map_w, map_h;

  do {
    uint8_t key = sys_readkey();

    switch (key) {
    case KEY_RIGHT:
      map_w = level_map->map_width;
      if (xpos < (map_w - 1)) {
        dir = 3;
      }
      break;
    case KEY_LEFT:
      if (xpos > 0) {
        dir = 4;
      }
      break;
    case KEY_DOWN:
      map_h = level_map->map_height;
      if (ypos < (map_h - 1)) {
        dir = 2;
      }
      break;
    case KEY_UP:
      if (ypos > 0) {
        dir = 1;
      }
      break;
    case KEY_CONFIRM:
      dir = 5;
      break;
    case KEY_ESC:
      return -1;
    }
  } while (dir == -1);

  target_dir = (int8_t)dir;
  target_x = dir_delta[dir].dx + xpos;
  target_y = dir_delta[dir].dy + ypos;

  return dir;
}

// KEH: seg000:B45
static void draw_which_way(void)
{
  ui_region_set_active(&message_region, 0);
  ui_active_region_clear();

  ui_region_print_str("Which way?", 1, 1);

  ui_region_print_centered_str("^",         0);
  ui_region_print_centered_str("< space >", 1);
  ui_region_print_centered_str("v",         2);

  ui_region_refresh_active();
}

// KEH: seg000:B95
// Track which cell was targetted?
static int sub_B95(uint16_t xpos, uint16_t ypos)
{
  redraw_map_view();
  draw_which_way();

  int which_way = sub_A87(xpos, ypos);

  ui_active_region_clear();
  ui_region_newline_or_scroll();

  if (which_way == -1) {
    return 0;
  }

  int idx = level_map->map_width * target_y + target_x;
  return idx;
}

static int sub_CBDF(int player_idx)
{
  struct player_rec *p = &g_game_state.players[player_idx];

  if (bool_DAE6) {
    return player_idx;
  }

  ui_refresh_all();

  int result;

  if (p->cmd_arg == 0x0B) {
    printf("%s: unimplemented (2D0A) (%d)\n", __func__, player_idx);
  } else {
    result = sub_B95(g_game_state.x_pos, g_game_state.y_pos);
  }

  p->unknown_148 = result;
  if (p->unknown_148 != 0) {
    return player_idx;
  }
  return -1;
}

// KEH: seg000:CAE6
static bool change_panel(uint16_t key,
    enum panel *dst, enum panel left_val,
    enum panel right_val)
{
  bool handled = false;

  if (key == KEY_LEFT) {
    *dst = left_val;
    handled = true;
  } else if (key == KEY_RIGHT) {
    *dst = right_val;
    handled = true;
  }

  return handled;
}

static void menu_return(struct cmd_menu *m, int16_t v)
{
  m->state = MENU_RETURN;
  m->result = v;
}

static void menu_page(struct cmd_menu *m, int dir)
{
  if (dir < 0) {
    if (m->scroll < 8) return;
    m->scroll -= 8;
  } else {
    if (m->total - m->scroll <= m->page_count) return;
    m->scroll += 8;
  }
  m->page_count = draw_inventory_list(m->player, &m->scroll, &m->total);
}

/* letter-command tail: CDE4 / CDF1 / CE4F */
static void menu_commit(struct cmd_menu *m)
{
  if (!sub_CB58(m->player_idx)) {
    m->player = NULL;                /* forces scroll reset next iteration */
    return;
  }
  menu_return(m, sub_CBDF(m->player_idx));
}

/* digit key: pick entry n on the current page (CF06..CEE2) */
static void stats_pick_entry(struct cmd_menu *m, int8_t key)
{
  if (key < 0 || !isdigit((unsigned char)key)) return;

  int16_t n = key & 0x0F;
  if (n <= 0 || n > m->page_count) return;

  int16_t entry = (int16_t)item_entry_table[m->scroll + n - 1];
  m->player->cmd_arg = (uint8_t)entry;

  if (bool_DAE6) { menu_return(m, m->player_idx); return; }
  if (!inventory_action_menu(m->player_idx, entry, m->flag)) return;

  uint8_t t = m->player->cmd_type;     /* presumably set by inventory action */
  if ((m->flag && (t == 0x0C || t == 0x0D)) || t == 6) {
    menu_return(m, m->player_idx);
  } else {
    menu_return(m, sub_CBDF(m->player_idx));
  }
}

static void panel_stats(struct cmd_menu *m)
{
  const char cmd_keys[] = "SIDWACL";   /* index == cmd_arg */

  m->page_count = draw_inventory_list(m->player, &m->scroll, &m->total);

  uint8_t key = sys_readkey();
  if (key == KEY_ESC) {
    m->state = MENU_CANCEL;
    return;
  }

  m->player->cmd_type = 0x0A;

  /* S/I/D/W/A/C/L */
  const char *c = strchr(cmd_keys, key);
  if (c) {
    m->player->cmd_arg = (uint8_t)(c - cmd_keys);
    menu_commit(m);
    return;
  }

  switch (key) {
  case 'V':
    if (m->player->affliction) sub_CA0B(m->player);
    break;
  case KEY_LEFT:
  case KEY_RIGHT:
    change_panel(key, &m->mode, PANEL_PASSIVE, PANEL_ACTIVE);
    break;
  case KEY_UP: menu_page(m, -1); break;
  case KEY_DOWN: menu_page(m, +1); break;
  case 0x3B: case 0x3C: case 0x3D: case 0x3E: case 0x3F:     /* F1-F5 */
    handle_fkeys(key, &m->player_idx, 6, m->no_confirm, 1);
    break;
  default:
    stats_pick_entry(m, key);
    break;
  }
}

static void panel_active(struct cmd_menu *m)
{
  struct player_rec *p = m->player;

  int16_t sel = draw_active_skills(m->player_idx, &m->active_state, true, 1);

  if (handle_fkeys(sel + 0x46, &m->player_idx, 6, m->no_confirm, 1))
    return;

  if (change_panel(sel, &m->mode, PANEL_STATS, PANEL_PASSIVE))
    return;

  if (sel < 0) {
    if (sel == -1) {
      m->state = MENU_CANCEL;
    }
    return;
  }

  if (!sub_CB58(m->player_idx)) {
    return;
  }

  p->cmd_arg = (uint8_t)item_entry_table[sel];

  if (p->cmd_arg == 0 || p->cmd_arg == 0x0B || p->cmd_arg == 4) {
    if (bool_DAE6) return;

    if (use_medic_skill(m->player_idx, 1, !m->flag)) {
      menu_return(m, m->player_idx);
    }
    return;
  }

  p->cmd_type = 0x0A;
  p->cmd_arg += 0x0C;

  if (m->flag && (p->cmd_arg == 0x19 || p->cmd_arg == 0x1A)) {
    menu_return(m, m->player_idx);
  } else {
    menu_return(m, sub_CBDF(m->player_idx));
  }
}

static void panel_passive(struct cmd_menu *m)
{
  int16_t sel = draw_passive_skills(m->player_idx, &m->passive_state, true, 1);

  if (handle_fkeys(sel + 0x46, &m->player_idx, 6, m->no_confirm, 1)) {
    return;
  }

  if (sel == -1) {
    m->state = MENU_CANCEL;
    return;
  }

  change_panel(sel, &m->mode, PANEL_ACTIVE, PANEL_STATS);
}

// KEH: seg000:0xCC58
// F-key handler - character skill/action menu.
// Returns player index on action completion, or -1 on ESC/exit.
int show_character_sheet(uint16_t player_idx, bool flag)
{
  struct cmd_menu m = {
    .player_idx = player_idx,
    .flag = flag,
    .no_confirm = flag || bool_DAE6,
    .mode = PANEL_STATS,
    .state = MENU_RUN
  };

  struct ui_region *saved_region;

  saved_region = active_region;

  while (m.state == MENU_RUN) {
    if (m.player != &g_game_state.players[m.player_idx]) {
      m.player = &g_game_state.players[m.player_idx];
      m.scroll = m.active_state = m.passive_state = 0;
    }

    ui_region_set_active(&region_1CB4, true);
    sub_C68D(m.player, m.mode == PANEL_STATS);
    m.page_count = draw_inventory_list(m.player, &m.scroll, &m.total);
    draw_active_skills(m.player_idx, &m.active_state, false, (m.mode == PANEL_ACTIVE) ? 1 : 0);
    draw_passive_skills(m.player_idx, &m.passive_state, false, (m.mode == PANEL_PASSIVE) ? 1 : 0);

    ui_region_refresh(&whole_screen);

    switch (m.mode) {
    case PANEL_STATS:
      panel_stats(&m);
      break;

    case PANEL_ACTIVE:
      panel_active(&m);
      break;
    case PANEL_PASSIVE:
      panel_passive(&m);
      break;
    }
  }

  if (m.state == MENU_CANCEL) {
    ui_region_set_active(saved_region, false);
    return -1;
  }
  return m.result; // No restoring region
}

// KEH:seg000:0xDAB0
static void sub_DAB0()
{
  draw_borders(1000);
}

