/*
 * Fountain of Dreams - Reverse Engineering Project
 *
 * Copyright (c) 2018-2020,2025-2026 Devin Smith <devin@devinsmith.net>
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
#include <string.h>

#include "anim.h"
#include "archtype.h"
#include "cursor.h"
#include "game.h"
#include "hexdump.h"
#include "level.h"
#include "npc.h"
#include "platform.h"
#include "random.h"
#include "resource.h"
#include "script.h"
#include "services.h"
#include "sfx.h"
#include "ui.h"

// currently in main.c
extern bool bool_DAE6;
extern uint8_t byte_1834;
extern uint16_t word_D1D8;
extern unsigned char *scr_decompressed;

// currently in ui.c
extern struct ui_region *active_region;

// KEH: DSEG:0x1A32
static uint16_t word_1A32 = 0;

// KEH: DSEG:BEC0
uint16_t word_BEC0 = 0;

// KEH: DSEG: 0xD9B4 (a pointer to something)
uint16_t dword_D9B4 = 0;

// KEH DSEG:0xD9D0
uint16_t word_D9D0 = 0;

// KEH DSEG:0x12BB9 - flag set after consume_key
static uint8_t byte_12BB9 = 0;

// Number of script opcodes is 76?

// KEH: DSEG:0x1981-0x19CC
static const uint8_t skip_table[76] = {
  4, 2, 1, 1, 3, 3, 2, 2, 0, 3, 2, 2, 4, 2, 0, // 1981-198F
  1, 1, 3, 1, 4, 3, 2, 0, 1, 3, 2, 4, 2, 5, 7, // 1990-199E
  5, 1, 2, 0, 3, 2, 2, 1, 0, 1, 0, 4, 2, 2, 2, // 199F-19AD
  1, 0, 3, 0, 0, 2, 0, 4, 2, 1, 1, 2, 1, 3, 3, // 19AE-19BC
  0, 2, 1, 3, 2, 2, 2, 0, 0, 1, 3, 4, 0, 3, 1, // 19BD-19CB
  1 // 19CC
};

typedef enum { ARG_END = 0, ARG_U8, ARG_U16 } arg_type_t;

// Argument list of each script operand containing types and number
// of arguments.
static const uint8_t script_op_args[][6] = {
  /* 0 */  { ARG_END },
  /* 1 */  { ARG_U8, ARG_END },
  /* 2 */  { ARG_U8, ARG_U8, ARG_END },
  /* 3 */  { ARG_U16, ARG_END },
  /* 4 */  { ARG_U8, ARG_U8, ARG_U8, ARG_END },
  /* 5 */  { ARG_U8, ARG_U16, ARG_END },
  /* 6 */  { ARG_U8, ARG_U8, ARG_U8, ARG_U8, ARG_END },
  /* 7 */  { ARG_U8, ARG_U8, ARG_U16, ARG_END },
  /* 8 */  { ARG_U16, ARG_U16, ARG_END },
  /* 9 */  { ARG_U8, ARG_U8, ARG_U8, ARG_U16, ARG_END },
  /* 10 */ { ARG_U8, ARG_U8, ARG_U8, ARG_U16, ARG_U16, ARG_END },
};

// KEH: seg000:0x8F3E
// Given a cursor pointing at the start of a packed table of null-terminated
// strings, skip past `index` of them and return a char* to the start of
// string.
const char *get_nth_string(const char_cursor *cursor, uint16_t index)
{
  const char *p = cursor->base + cursor->offset;

  while (index-- != 0) {
    // Find string end.
    p += strlen(p) + 1;
  }

  return p;
}

// KEH: seg000:0xA79A
static void sub_A79A(struct data_cursor *data, uint16_t index)
{
  ui_region_newline_or_scroll();
  ui_region_newline_or_scroll();
  byte_1834 = 1;
  active_region->lines_since_pause = 0;

  char_cursor c = {
    .base = (const char *)data->base,
    .offset = data->offset
  };

  const char *str = get_nth_string(&c, index);

  ui_region_print_str(str, -1, -1);
  ui_region_refresh_active();
}

// KEH: seg000:0x8F9D
void sub_8F9D(struct char_cursor *string_table, uint16_t index)
{
  ui_region_set_active(bool_DAE6 ? &region_1CD0 : &popup_region, true);
  active_region->lines_since_pause = active_region->max_y_cursor_pos - active_region->initial_y_cursor_pos;
  byte_1834 = 1;
  const char *s = get_nth_string(string_table, index);
  ui_region_print_str(s, 0, 0);
}

static void sub_987A(struct char_cursor *data, uint16_t index)
{
  struct ui_region *saved_region = active_region;
  sub_8F9D(data, index);
  ui_region_refresh_active();

  // Wait for confirmation key.
  while (sys_readkey() != KEY_CONFIRM);

  // loc_9898
  ui_region_set_active(saved_region, false);
  byte_1834 = 0;
}

// KEH: seg000:0x8F63
static void sub_8F63(char_cursor *data, uint16_t index)
{
  const char *str = get_nth_string(data, index);
  ui_region_set_active(active_region, true);
  ui_region_print_str(str, 0, 0);
}

// KEH: seg000:0x9780
// Print a Y/N prompt, then block until the player presses Y or N.
// Returns true for Y, false for N. Any other key is ignored.
static bool prompt_yes_no(int x, int y)
{
  ui_region_print_str("Y)es  N)o", x, y);
  ui_region_refresh_active();

  for (;;) {
    uint8_t key = sys_readkey();
    if (key == 'Y') return true;
    if (key == 'N') return false;
  }
}

// KEH: seg000:0x97D2
bool str_table_prompt_yn(uint16_t index, char_cursor *data)
{
  struct ui_region *saved_region = active_region;

  ui_region_set_active(bool_DAE6 ? &region_1CD0 : &popup_region, true);
  sub_8F63(data, index);

  ui_region_newline_or_scroll();
  ui_region_newline_or_scroll();

  bool yes = prompt_yes_no(0, -1);

  ui_region_set_active(saved_region, false);

  return yes;
}

// KEH: seg000:0x8B08
// sub_8B08: find the first NPC whose byte at 0x49 equals id.
// Returns the base pointer to the NPC or NULL if none match.
unsigned char *sub_8B08(uint16_t id, uint16_t *out_index)
{
  uint8_t npc_count = level_map->npc_count;

  for (uint16_t i = 0; i < npc_count; i++) {
    unsigned char *entry = npc_base + (i * 0x68);
    if (entry[0x49] == id) {
      *out_index = i;
      return entry;
    }
  }
  return NULL;
}

// KEH: seg000:0xDF48
static void sub_DF48(struct data_cursor *cursor, uint16_t *out, uint16_t want)
{
  uint16_t raw    = cursor_read_u8(cursor);
  uint16_t masked = raw & 0x0F;

  uint16_t *o = out;
  *o++ = masked;

  if (masked == want) {
    *o++ = cursor_read_u8(cursor);

    uint16_t chain_idx = raw >> 3;
    const uint8_t *args = script_op_args[chain_idx / 2];

    for (const uint8_t *a = args; *a != ARG_END; a++) {
      *o++ = (*a == ARG_U8) ? cursor_read_u8(cursor) : cursor_read_u16(cursor);
    }
  } else {
    uint8_t selector = cursor->base[cursor->offset];
    uint8_t width    = skip_table[selector];
    cursor->offset += width + 1;
  }
}

// KEH: seg000:0xD8CD
void sub_D8CD(int npc_idx)
{
  // Check if anyone is alive?
  int party_result = check_party_condition(1);
  // Sizeof npc is 0x68 bytes.
  unsigned char *entry = npc_base + (npc_idx * 0x68);
  uint8_t stat = entry[0x63];

  sub_B360(stat, (char *)entry);

  ui_draw_party_roster(party_result, true, true);
  bool_DAE6 = true;
}

static void op_A808(uint16_t op, uint16_t arg, uint16_t extra)
{
  level_cell_op(level_map_player_pos, op, arg, extra);
}

static void sub_B498(const struct player_rec *player, int y_pos)
{
  char buffer[32];

  ui_region_set_active(&region_1CEC, false);
  ui_active_region_clear();

  snprintf(buffer, sizeof(buffer), "%s, you have $%d", player->name, g_game_state.money);
  ui_region_print_centered_str(buffer, y_pos);
}

static void sub_B5FF(const struct player_rec *player)
{
  sub_B498(player, 1);
  ui_region_refresh_active();
  ui_region_set_active(&region_1CD0, false);
}

/* sub_BB43 (seg000:BB43) */
void list_cb_print_name_value(uint16_t row, uint16_t index, void *ud)
{
  char buf[48];
  struct npc_service *svc = static_cast<struct npc_service *>(ud);

  snprintf(buf, sizeof(buf), "%1d>%-16.16s %6d", row, svc->services[index].name, svc->services[index].price);

  ui_region_print_str(buf, 0, row + 1);
}

static void sub_CB19(int player_num, uint16_t arg2)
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

// KEH: DSEG: 0xCB80
// Handle Function keys, usually F1-F5
bool handle_fkeys(uint16_t key, uint16_t *arg0, uint16_t arg2,
                         uint16_t arg3, uint16_t arg4)
{
  if (key < 0x3B) {
    return false;
  }

  if (key >= (uint16_t)(g_game_state.party_size + 0x3B)) {
    return false;
  }

  int player_num = key - 0x3B;
  struct player_rec *current_player = &g_game_state.players[player_num];
  int condition_status = get_player_condition_status(current_player);
  if (condition_status < arg2) {
    if (arg3 != 0) {
      return false;
    }

    *arg0 = player_num;
    return true;
  }

  sub_CB19(player_num, arg4);
  return false;
}

static int service_req_stat(const struct player_rec *p, struct service_type *e)
{
  switch (e->req_kind) {
  // 0xBCDE
  case 0: return p->rank;
  // 0xBCF0
  case 1: return p->unknown_5A;
  // 0xBD01
  case 2: return p->condition;
  // 0xBD0A
  case 3: return p->max_condition;
  // 0xBD12
  case 4: return p->attributes[e->req_value];
  // 0xBD1D
  case 5: return p->skills[e->req_value];   /* active */
  // 0xBD28
  case 6: return p->skills[16 + e->req_value];   /* passive */
  // 0xBD33
  case 7:
  default:
    return 0;
  }
}

static bool service_apply(struct player_rec *p, struct service_type *s,
    const struct class_rec *cls)
{
  uint8_t arg = s->effect_arg;
  uint16_t cap_idx;
  uint8_t *value;

  switch (s->effect) {
  // 0xBDBC
  case 0: // Increase rank
    if (p->rank >= 100)
      return false;
    p->rank++;
    return true;

  // 0xBDD2
  case 1:
    if (p->unknown_5A >= 9999999)
      return false;
    p->unknown_5A++;
    return true;

  // 0xBDF5
  case 2:
    if (p->condition >= p->max_condition)
      return false;
    p->condition++;
    return true;

  // 0xBE0A
  case 3:
    if (p->max_condition >= cls->max_condition_cap)
      return false;
    p->max_condition++;
    return true;

  // 0xBE21
  case 4:
    value = &p->attributes[arg];
    cap_idx = s->req_value;        // Yes it's reg_value, not effect_arg (bug in original?)
    break;

  case 5:     // 0xBE3C active skills
  case 6:     // 0xBE50: passive skills
   value = &p->skills[(s->effect == 6 ? 16 : 0) + arg];
   cap_idx = *(uint16_t *)&hds_res->bytes[0x3E6]; // 1000 ???
   if (cap_idx > 40) {
     printf("%s: cap_idx too large!! 0x%04X\n", __func__, cap_idx);
     cap_idx = 0;
   }
   break;

  // 0xBE5B:
  case 7: {   /* cure an affliction bit */
    uint8_t mask = (arg < 8) ? (1u << arg) : 0;
    if (!(p->affliction & mask))
      return false;
    p->affliction &= ~mask;
    if (arg == 7) {
      p->relief_hours = 0;
      p->mutations = 0;
      p->unknown_57 = 0;
      p->pending_mutation = 0;
    }
    return true;
  }

  default:
    // TODO
    printf("%s: not implemented, effect: %d always false\n", __func__, s->effect);
    return false;
  }

  /* shared tail for cases 4-6 (loc_BE2D) */
  if (cls->caps[cap_idx] <= *value)
    return false;
  (*value)++;
  return true;
}

// KEH: seg000:0xBBC8
static void shop_services_menu(uint16_t arg)
{
  bool leave = false; // var_2
  uint16_t var_1E = 0;

  struct npc_service *svc = service_get_by_npc(arg);
  printf("%s: Services: %s (0x%02X)\n", __func__, svc->name, svc->anim_id);
  sub_B360(svc->anim_id, svc->name);
  uint16_t var_6 = check_party_condition(5);

  // BC3F
  while (!leave) {
    ui_draw_party_roster(var_6, true, true);
    struct player_rec *current_player = &g_game_state.players[var_6];
    sub_B5FF(current_player);

    // BC5D
    struct class_rec *cls = archtype_record(current_player->unknown_48);
    // BC77

    int choice = ui_scroll_list_menu(svc, svc->count, &var_1E,
        "Which service?\r  Service         Price",
        list_cb_print_name_value, false);

    // BC97
    printf("Choice is: %d\n", choice);

    if (choice >= 0 && choice <= 9) {
      // BCA1
      struct service_type *e = &svc->services[choice];
      const char *err = NULL;

      if (e->price > g_game_state.money) {
        err = "You do not have the funds for that.";
      } else if (service_req_stat(current_player, e) < e->req_value) {
        err = "That service is not available to you at this time.";
      }

      if (!err) {
        if (service_apply(current_player, e, cls)) {
          g_game_state.money -= e->price;
          ui_draw_party_roster(var_6, 1, 1);
          continue;
        }
        err = "You have no need for this service.";
      }
      sub_B2F0(err, 0, 1);
    } else if (choice == KEY_ESC) {
      ui_active_region_clear();
      ui_region_refresh_active();
      leave = true;
    } else {
      // F1-F5 keys
      handle_fkeys(choice + 0x46, &var_6, 5, 0, 0);
    }
  }

  // BF39
  if (!bool_DAE6) {
    ui_refresh_all();
  } else {
    sub_B3DF(-1);
  }
}

// KEH: seg000:sub_D23B (seg000:BB43) */
void list_cb_print_player_names(uint16_t row, uint16_t index, void *ud)
{
  char buf[48];
  struct player_rec *player = &g_game_state.players[index];

  snprintf(buf, sizeof(buf), "%1d> %-19.19s", row, player->name);

  ui_region_print_str(buf, 0, row + 1);
}

// KEH: seg000:70B4 */
void list_cb_print_stored(uint16_t row, uint16_t index, void *ud)
{
  char buf[48];
  struct player_rec *player = &level_map->stored_npc[index];

  snprintf(buf, sizeof(buf), "%1d> %-19.19s", row, player->name);

  ui_region_print_str(buf, 0, row + 1);
}

// KEH: seg000:0x7140
static void sub_7140()
{
  uint16_t var_10 = 0;
  struct ui_region *saved_region = active_region;
  bool done = false;

  ui_region_set_active(bool_DAE6 ? &region_1CD0 : &popup_region, !bool_DAE6);

  // Jump to 736F
  while (!done) {
    ui_active_region_clear();

    ui_region_print_str("What do you wish?\r\r\r1. Retrieve a member\r2. Store a member\r\rL)eave", 0, 0);
    ui_region_refresh_active();
    int key = sys_readkey();
    if (key == '1') {
      // Retrieve member (71AE)
      if (level_map->npc_stored == 0) {
        ui_display_msg("\rThere's no one here!");
      } else if (g_game_state.party_size == 5) {
        ui_display_msg("\rYour party is full!");
      } else {
        // 0x71CC
        printf("%s: Retrieval not implemented (0x71CC)\n", __func__);
        int choice = ui_scroll_list_menu(NULL, level_map->npc_stored,
            &var_10, "Pick up whom?", list_cb_print_stored, false);

        if (choice >= 0 && choice < 3) {
          struct player_rec *chosen = &level_map->stored_npc[choice];
          struct player_rec *empty = &g_game_state.players[g_game_state.party_size];
          memcpy(empty, chosen, sizeof(struct player_rec));
          level_map->npc_stored--;
          g_game_state.party_size++;

          // This really might not be correct, but I don't know what unknown_flags_table
          // is for yet
          g_game_state.unknown_flags_table[chosen->unknown_49] &= ~0x01;
          sub_7E09();
          ui_party_refresh();
        }
      }
    } else if (key == '2') {
      // Store a member (72BD)
      if (g_game_state.party_size == 1) {
        ui_display_msg("\rWith you gone, who's gonna type?");
      } else if (level_map->npc_stored == 3) {
        ui_display_msg("\rWe're full right now!");
      } else {
        int choice = ui_scroll_list_menu(NULL, g_game_state.party_size,
            &var_10, "Who will stay?", list_cb_print_player_names, false);

        if (choice >= 0 && choice < 5) {
          struct player_rec *saved = &level_map->stored_npc[level_map->npc_stored];
          struct player_rec *chosen = &g_game_state.players[choice];
          memcpy(saved, chosen, sizeof(struct player_rec));
          level_map->npc_stored++;

          party_remove_member(choice);
          sub_7E09();
          ui_party_refresh();
        }
      }
    } else if (key == 'L') {
      // Leave
      done = true;
    }
  }
  // 7378
  ui_region_set_active(saved_region, false);
}

// KEH: seg000:0x98B1
void sub_98B1(void)   // e.g. update_player_cell_ptr
{
  struct map_cell *cell = map_cell_at(level_map, g_game_state.x_pos, g_game_state.y_pos);

  level_map_player_pos = cell;
  dword_D9B4           = cell->script_offset;
  word_D1D8            = 0;
}

enum cond_op { COND_SET = 0, COND_AND = 1, COND_OR = 2 };

// KEH: seg000:972A
// Allows scripts to write compound tests like "A && B || C" by combining
// conditionals.
static uint8_t cond_combine(uint8_t *accum, uint8_t value,
                            uint16_t *pending, uint16_t next)
{
    switch (*pending) {
    case COND_SET: *accum = value;                    break;
    case COND_AND: *accum = (*accum != 0 && value != 0); break;
    case COND_OR:  *accum = (*accum != 0 || value != 0); break;
    default:       /* leave *accum unchanged */       break;
    }

    *pending = next;
    return *accum;
}

#define TOKEN_MAX_ARGS 5
#define TOKEN_BUF_LEN  (2 + TOKEN_MAX_ARGS)   // type, op, then up to 5 args

// KEH: seg000:0x98F4
// Processes scripted data referenced by ptr for a given event/command type.

enum script_result {
  SCRIPT_CONTINUE,
  SCRIPT_RETURN_TRUE,
  SCRIPT_RETURN_FALSE,
};

// State shared across the opcodes of a single script invocation. Variables and
// branch tokens persist between tokens, so they are kept for the whole run.
struct script_ctx {
  struct data_cursor cursor;    // start of this script's data
  struct data_cursor data_ptr;  // current token read position
  uint16_t cmd_type;
  uint16_t token[TOKEN_BUF_LEN];
  uint8_t variables[20];   // [bp-132h], size assumed
  uint8_t branch_token[20];
  uint8_t variable_idx;    // [bp-112h]
  int32_t acc; // [bp-5Ch] low word [bp-5Ah] high word
  uint16_t word_11Ch;     /* [bp-11Ch] */
  uint8_t  chain_value;   /* [bp-74h]  */
  uint16_t chain_op;      /* [bp-48h]  */
};

// 0x0C - Prompt for new location and enter it.
// 0xA9EF
static enum script_result script_op_new_location(struct script_ctx *ctx)
{
  uint16_t x    = ctx->token[2];
  uint16_t y    = ctx->token[3];
  uint16_t dest = ctx->token[4];   // 0 = go back, 1 = same map, else map + 1
  uint16_t mode = ctx->token[5];   // 0 = ask first; 2 = special ending
  struct game_state *g = &g_game_state;

  char_cursor c = {
    .base = "Enter new location?",
  };

  bool confirmed = (mode != 0) ||
                   str_table_prompt_yn(0, &c);

  if (!confirmed) {
    // No confirmation, just fall through to end of script.
  } else if (dest == 0) {
    // Return to previous map
    if (g->map_depth != 0) {
      save_game_state();
      g->map_depth--;
      sub_8C(g->map_stack[g->map_depth]);
      set_party_position(g->map_x[g->map_depth], g->map_y[g->map_depth]);
    }
  } else if (dest == 1) {
    // teleport within this map
    set_party_position(x, y);
  } else {
    uint16_t map = dest - 1;
    uint16_t i;
    bool found = false;

    save_game_state();
    g->map_x[g->map_depth] = g->x_pos;
    g->map_y[g->map_depth] = g->y_pos;

    for (i = 0; i <= g->map_depth; i++) {
      if (g->map_stack[i] == map) {
        found = true;
        break;
      }
    }

    if (found) {
      g->map_depth = i;
    } else {
      g->map_stack[++g->map_depth] = map;
    }

    g->map_x[g->map_depth] = x;
    g->map_y[g->map_depth] = y;

    sub_8C(map);
    set_party_position(g->map_x[g->map_depth],
        g->map_y[g->map_depth]);
  }

  if (mode == 2) {
    sub_98B1();
  } else {
    word_D1D8 = 0xFFFF;
  }

  do_expand = false;
  if (!bool_DAE6) {
    redraw_map_view();
  }

  return SCRIPT_RETURN_TRUE;
}

// 0x13 - Test the accumulator and chain the result into the current condition
//   token[2] = comparison selector
//   token[3] = how to join with the NEXT test (COND_SET/AND/OR)
//   token[4] = immediate value (used by selectors 0-5)
// 0xA607
static enum script_result script_op_test_condition(struct script_ctx *ctx)
{
  uint16_t sel = ctx->token[2];
  uint8_t result;

  if (sel < 12) {
    int32_t rhs = (sel < 6) ? (uint16_t)ctx->token[4]
                            : (uint16_t)ctx->word_11Ch;

     switch (sel % 6) {
     case 0:  result = ctx->acc == rhs; break;
     case 1:  result = ctx->acc >  rhs; break;
     case 2:  result = ctx->acc <  rhs; break;
     case 3:  result = ctx->acc >= rhs; break;
     case 4:  result = ctx->acc <= rhs; break;
     default: result = ctx->acc != rhs; break;
     }
  } else if (sel < 15) {
    result = ctx->acc == sel - 12;
  } else {
    result = ctx->acc == sel - 15;
  }

  ctx->variables[ctx->variable_idx] = cond_combine(&ctx->chain_value, result,
                                       &ctx->chain_op, ctx->token[3]);
  return SCRIPT_CONTINUE;
}

// 0x14 - Compare a branch variable, recording the result for a following 0x15.
// 0xA71E
static enum script_result script_op_branch_compare(struct script_ctx *ctx)
{
  bool want_set;

  switch (ctx->token[2]) {
  case 0:
  case 2:
  case 4:
    want_set = false;
    break;
  case 1:
  case 3:
  case 5:
    want_set = true;
    break;
  default:
    return SCRIPT_CONTINUE;
  }

  bool answer_set = (ctx->variables[ctx->variable_idx] != 0); // [bp+si-132h]
  if (answer_set == want_set) {
    // A74D
    ctx->branch_token[ctx->variable_idx] = 1;

    // set cursor
    ctx->data_ptr.offset = ctx->cursor.offset + ctx->token[3];
    return SCRIPT_CONTINUE;
  }

  // loc_A76C
  ctx->branch_token[ctx->variable_idx] = 0;
  ctx->variable_idx++;
  return SCRIPT_CONTINUE;
}

// 0x15 - Follow a branch previously set up by 0x14.
static enum script_result script_op_branch(struct script_ctx *ctx)
{
  // A778
  if (ctx->branch_token[ctx->variable_idx] != 0) {
    ctx->variable_idx++;
    return SCRIPT_CONTINUE;
  }

  // A756
  ctx->data_ptr.offset = ctx->cursor.offset + ctx->token[2];
  return SCRIPT_CONTINUE;
}

// 0x16 - Pop the branch variable stack.
static enum script_result script_op_branch_end(struct script_ctx *ctx)
{
  // A789
  if (ctx->variable_idx > 0) {
    ctx->variable_idx--;
  }
  return SCRIPT_CONTINUE;
}

// 0x20 - Create a random number, and put it into variable stack
static enum script_result script_op_random_number(struct script_ctx *ctx)
{
  ctx->acc = game_random_range(ctx->token[2], ctx->token[3]);
  return SCRIPT_CONTINUE;
}

// 0x27 - Prompt the player and store the Y/N answer as a branch variable.
static enum script_result script_op_prompt_yn(struct script_ctx *ctx)
{
  // AE69
  struct char_cursor tmp_cursor;

  tmp_cursor.base = (const char *)ctx->cursor.base;
  tmp_cursor.offset = ctx->cursor.offset +
      *(uint16_t *)(ctx->cursor.base + ctx->cursor.offset + 2);
  ctx->variables[ctx->variable_idx] =
      str_table_prompt_yn(ctx->token[2], &tmp_cursor);
  return SCRIPT_CONTINUE;
}

// 0x34 - Relocate an NPC and optionally hand control to its script.
static enum script_result script_op_move_npc(struct script_ctx *ctx)
{
  // AF85
  uint16_t npc_id;
  unsigned char *npc_base = sub_8B08(ctx->token[2], &npc_id);

  // npc_base is in [bp-60h]
  if (npc_base == NULL) {
    return SCRIPT_CONTINUE;
  }

  uint8_t val = npc_base[0x49];
  if ((g_game_state.unknown_flags_table[val] & 0x02) == 0) {
    // AFB4
    if (ctx->token[1] == 0x34) {
      level_set_cell(npc_base[0x5B], npc_base[0x5C], 0);
      // AFD0
      npc_base[0x5B] = ctx->token[3];
      npc_base[0x5C] = ctx->token[4];
      level_set_cell_nearby(npc_base[0x5F], npc_base[0x5B], npc_base[0x5C],
          npc_base[0x65]);
    }
    // 0xB00C ?
    npc_base[0x60] = 0xFF;
    sub_7E09();
  }
  if (ctx->token[5] != 1 && ctx->token[1] != 0x4B) {
    return SCRIPT_CONTINUE;
  }
  // 0xB028
  if (ctx->token[5] == 1) {
    npc_base[0x50] |= 0x80;
  }
  // 0xB037
  dword_D9B4 = *(uint16_t *)(npc_base + 0x66);
  word_D1D8 = 6;
  word_D9D0 = 0; // XXX: should be [bp-00A2]
  word_BEC0 = 0; // XXX: should be [bp-00A4]
  bool_DAE6 = false;
  // varD2 = 1;   // [bp-00D2]
  do_expand = false;
  return SCRIPT_RETURN_TRUE;
}

// 0x39 - Display a message and wait for confirmation.
static enum script_result script_op_show_message(struct script_ctx *ctx)
{
  // A7E6
  struct char_cursor tmp_cursor;

  tmp_cursor.base = (const char *)ctx->cursor.base;
  tmp_cursor.offset = ctx->cursor.offset +
      *(uint16_t *)(ctx->cursor.base + ctx->cursor.offset + 2);
  sub_987A(&tmp_cursor, ctx->token[2]);
  return SCRIPT_CONTINUE;
}

// 0x3A - Store a value in an NPC's script-related field.
static enum script_result script_op_set_npc_field(struct script_ctx *ctx)
{
  // B063
  uint16_t npc_id;
  unsigned char *npc_base = sub_8B08(ctx->token[2], &npc_id);

  if (npc_base != NULL) {
    // Set some NPC value at 0x66 to token[3]
    *(uint16_t *)(npc_base + 0x66) = ctx->token[3];
    sub_7E09();
  }
  return SCRIPT_CONTINUE;
}

// 0x17 - Print a string from the script's string table.
static enum script_result script_op_show_text(struct script_ctx *ctx)
{
  struct data_cursor str_ptr;
  str_ptr.base = ctx->cursor.base;
  str_ptr.offset = ctx->cursor.offset;

  uint16_t op_offset = *(uint16_t *)(str_ptr.base + str_ptr.offset + 2);
  str_ptr.offset += op_offset;

  // A79A
  sub_A79A(&str_ptr, ctx->token[2]);
  return SCRIPT_CONTINUE;
}

// 0x1B - Apply an operation to the current map cell.
static enum script_result script_op_set_cell(struct script_ctx *ctx)
{
  // A824
  op_A808(0x1B, ctx->token[2], 0);
  return SCRIPT_CONTINUE;
}

// 0x1E - unknown
// 0xA9D2
static enum script_result script_op_change_map_cell(struct script_ctx *ctx)
{
  change_map_cell(ctx->token[1], ctx->token[4],
      ctx->token[2], ctx->token[3], ctx->token[5], 0);
  return SCRIPT_CONTINUE;
}

// 0x1F - Play a sound effect.
static enum script_result script_op_play_sound(struct script_ctx *ctx)
{
  play_sound(ctx->token[2]);
  return SCRIPT_CONTINUE;
}

// 0x2D - Open the NPC's services menu.
static enum script_result script_op_services_menu(struct script_ctx *ctx)
{
  // AE47
  shop_services_menu(ctx->token[2]);
  return SCRIPT_CONTINUE;
}

// 0x45 - Set the current direction and recenter the map.
static enum script_result script_op_center_map(struct script_ctx *ctx)
{
  // B168
  // Previously this set 1A46, but just set g_game_state.in_water directly.
  g_game_state.in_water = ctx->token[3]; // boolean
  set_direction(current_direction);
  draw_map_center_tile();
  return SCRIPT_CONTINUE;
}

// 0x48 - Open the party retrieve/store menu.
static enum script_result script_op_party_menu(struct script_ctx *ctx)
{
  (void)ctx;
  sub_7140();
  return SCRIPT_CONTINUE;
}

// 0x4A - Show a picture
// KEH: seg000:0xB19D
static enum script_result script_op_show_picture(struct script_ctx *ctx)
{
  ui_show_picture(ctx->token[2]);
  return SCRIPT_CONTINUE;
}

typedef enum script_result (*script_op_fn)(struct script_ctx *);

// Opcode dispatch table, indexed by the token operation byte (ctx.token[1]).
// KEH: seg000:0xB1A7 - Original code uses jumps, but here we use function calls.
static const script_op_fn script_op_table[] = {
  /* 0x00 */ nullptr, // 0xA52D
  /* 0x01 */ nullptr, // 0x9A31
  /* 0x02 */ nullptr, // 0x9AC8
  /* 0x03 */ nullptr, // 0x9B1C
  /* 0x04 */ nullptr, // 0x9B2B
  /* 0x05 */ nullptr, // 0x9B43
  /* 0x06 */ nullptr, // 0x9B62
  /* 0x07 */ nullptr, // 0x9BDB
  /* 0x08 */ nullptr, // 0x9C64
  /* 0x09 */ nullptr, // 0x9CE4
  /* 0x0A */ nullptr, // 0x9D0B
  /* 0x0B */ nullptr, // 0x9DD7
  /* 0x0C */ script_op_new_location, // 0xA9EF
  /* 0x0D */ nullptr, // 0x9F54
  /* 0x0E */ nullptr, // 0x9FA3
  /* 0x0F */ nullptr, // 0x9FF9
  /* 0x10 */ nullptr, // 0xA48E
  /* 0x11 */ nullptr, // 0xA4FA
  /* 0x12 */ nullptr, // 0xA594
  /* 0x13 */ script_op_test_condition, // 0xA607
  /* 0x14 */ script_op_branch_compare, // 0xA71E
  /* 0x15 */ script_op_branch, // 0xA778
  /* 0x16 */ script_op_branch_end, // 0xA789
  /* 0x17 */ script_op_show_text, // 0xA79A
  /* 0x18 */ nullptr, // 0xA830
  /* 0x19 */ nullptr, // 0xA7FE
  /* 0x1A */ nullptr, // 0xA817
  /* 0x1B */ script_op_set_cell, // 0xA824
  /* 0x1C */ script_op_change_map_cell, // 0xA9D2
  /* 0x1D */ nullptr, // 0xA9CC
  /* 0x1E */ script_op_change_map_cell, // 0xA9D2
  /* 0x1F */ script_op_play_sound,
  /* 0x20 */ script_op_random_number, // 0xAB2A
  /* 0x21 */ nullptr,
  /* 0x22 */ nullptr,
  /* 0x23 */ nullptr,
  /* 0x24 */ nullptr,
  /* 0x25 */ nullptr,
  /* 0x26 */ nullptr,
  /* 0x27 */ script_op_prompt_yn,
  /* 0x28 */ nullptr,
  /* 0x29 */ nullptr,
  /* 0x2A */ nullptr,
  /* 0x2B */ nullptr,
  /* 0x2C */ nullptr,
  /* 0x2D */ script_op_services_menu,
  /* 0x2E */ nullptr,
  /* 0x2F */ nullptr,
  /* 0x30 */ nullptr,
  /* 0x31 */ nullptr,
  /* 0x32 */ nullptr,
  /* 0x33 */ nullptr,
  /* 0x34 */ script_op_move_npc,
  /* 0x35 */ nullptr,
  /* 0x36 */ nullptr,
  /* 0x37 */ nullptr,
  /* 0x38 */ nullptr,
  /* 0x39 */ script_op_show_message,
  /* 0x3A */ script_op_set_npc_field,
  /* 0x3B */ nullptr,
  /* 0x3C */ nullptr,
  /* 0x3D */ nullptr,
  /* 0x3E */ nullptr,
  /* 0x3F */ nullptr,
  /* 0x40 */ nullptr,
  /* 0x41 */ nullptr,
  /* 0x42 */ nullptr,
  /* 0x43 */ nullptr,
  /* 0x44 */ nullptr,
  /* 0x45 */ script_op_center_map,
  /* 0x46 */ nullptr,
  /* 0x47 */ nullptr,
  /* 0x48 */ script_op_party_menu,
  /* 0x49 */ nullptr, // 0xB185
  /* 0x4A */ script_op_show_picture, // 0xB19D
  /* 0x4B */ nullptr, // 0xAF85
  /* 0x4C */ nullptr, // 0xA0E9
};

#define SCRIPT_OP_COUNT (sizeof(script_op_table) / sizeof(script_op_table[0]))

bool loc_98F4(uint16_t cell_val, int cmd_type, int party_idx, int arg4,
    int arg5)
{
  word_D1D8 = 0xFFFF;

  byte_12BB9 = 0;

  // Compute data pointer from index table
  uint16_t index = cell_val;
  if (index == 0xFFFF) {
    return false;
  }

  uint16_t table_val = *((uint16_t *)scr_decompressed + index);
  printf("%s: script offset: 0x%04X\n", __func__, table_val);

  struct script_ctx ctx = {};
  ctx.cursor.base   = scr_decompressed;
  ctx.cursor.offset = table_val + word_1A32; // Is word_1A32 always 0?
  ctx.cmd_type      = cmd_type;

  hexdump(scr_decompressed + table_val, 64);
  uint16_t unknown = (scr_decompressed[table_val + 1] << 8) | scr_decompressed[table_val];

  uint16_t bitmask = 1 << (uint8_t)cmd_type;
  if (!(unknown & bitmask)) {
    return false;
  }

  do_expand = true;
  set_current_player_name(party_idx);

  if (!bool_DAE6 && cmd_type == 6) {
    sub_D8CD(arg4);
  }

  // 999F
  if (bool_DAE6) {
    // 99A6
    // check_party_condition stores the result in -0xA2, which we use as party_idx.
    party_idx = check_party_condition(1);
  }

  // 99B4
  //
  // 99CF
  uint16_t script_op_len = (scr_decompressed[table_val + 3] << 8) | scr_decompressed[table_val + 2];
  printf("%s: script_op_len = 0x%04X (%d bytes, including header)\n", __func__, script_op_len, script_op_len);
  // 99EC
  ctx.data_ptr = ctx.cursor;
  ctx.data_ptr.offset += 4;
  unsigned int end_offset = ctx.cursor.offset + script_op_len;

  while (ctx.data_ptr.offset < end_offset) {
    // 9A01
    sub_DF48(&ctx.data_ptr, ctx.token, ctx.cmd_type);

    uint16_t token_type = ctx.token[0]; // 0xD0
    if (token_type != cmd_type) {
      // 99E2 (probably not correct)
      do_expand = false;
      return true;
    }
    uint16_t token_op = ctx.token[1]; // 0xCE

    // arg[0] = bp-0CCh token[2]
    // arg[1] = bp-0CAh token[3]
    // arg[2] = bp-0C8h token[4]
    // arg[3] = bp-0C6h token[5]

    enum script_result result;

    script_op_fn script_op = (token_op < SCRIPT_OP_COUNT)
        ? script_op_table[token_op] : nullptr;
    if (script_op == nullptr) {
      // Check out 0xB1A7 for script op codes.
      printf("%s: Unhandled token operation: 0x%02X (token_type: 0x%02X)\n", __func__, token_op, token_type);
      return false;
    }

    result = script_op(&ctx);

    if (result == SCRIPT_RETURN_TRUE) {
      return true;
    }
    if (result == SCRIPT_RETURN_FALSE) {
      return false;
    }
  }

  return true;
}
