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

#ifndef UI_H
#define UI_H

#include <stdint.h>
#include <stdbool.h>

#include "game.h"

#ifdef __cplusplus
extern "C" {
#endif

struct ui_rect {
  uint16_t x_pos; // Offset 0x0C
  uint16_t y_pos; // offset 0x0E
  uint16_t width; // offset 0x10
  uint16_t height; // offset 0x12
};

struct ui_unknown1 {
  uint16_t arg1;
  uint16_t arg2;
  uint16_t arg3;
  uint16_t arg4;
};

struct ui_unknown2 {
  uint16_t arg0; // BX
  uint16_t arg1; // BX+2
  uint16_t arg2; // BX+4
  uint16_t arg3; // BX+6
  uint16_t arg4; // BX+8
  uint16_t arg5; // BX+A
  struct ui_rect rect; // BX+C
};

// A UI region describes an area on the screen. A screen may have multiple
// regions.
struct ui_region {
  uint16_t initial_x_cursor_pos; // 0x00
  uint16_t initial_y_cursor_pos; // 0x02
  uint16_t max_x_cursor_pos; // 0x04
  uint16_t max_y_cursor_pos; // 0x06

  // Current X (horizontal) location of the cursor.
  uint16_t cursor_index_x; // 0x08
  uint16_t cursor_index_y; // 0x0A - Line start?

  // The rectangle structure defines the region's placement within the screen.
  struct ui_rect rect; // offset 0x0C - 0x12

  uint16_t line_number; // offset 0x14
  void (*func_ptr)(); // offset 0x16
  uint16_t lines_since_pause; // offset 0x18
  struct ui_rect *data_1A; // offset 0x1A
};

extern struct ui_region full_screen_region;
extern struct ui_rect whole_screen;
extern struct ui_region popup_region;
extern struct ui_region datetime_region;
extern struct ui_region message_region;
extern struct ui_region region_1C60;
extern struct ui_region region_1CD0;
extern bool do_expand;
extern bool bool_DAE6;
extern bool compact_borders;

void ui_region_newline_or_scroll();
void ui_region_queue_rect(const struct ui_rect *input);
void ui_region_queue(uint16_t ax, uint16_t di, uint16_t cx, uint16_t si);
void ui_region_refresh(struct ui_rect *input);
void ui_region_refresh_active();
void ui_region_set_active(struct ui_region *arg1, bool clear);
void ui_active_region_clear();
void ui_sub_034D();
void ui_draw_80_line(const uint16_t *src, uint16_t *dest);
void screen_draw(const unsigned char *bytes);
void ui_region_print_str(const char *str, int x_pos, int y_pos);
void ui_region_print_centered_str(const char *str, int y_pos);
void ui_print_positioned_str(const uint8_t *str);
void ui_display_msg(const char *msg);
void ui_display_msg_pos(const char *msg, int x, int y);
void sub_B2F0(const char *msg, int arg2, int y_pos);

int ui_draw_scroll_list_page(void *ud,
    uint16_t scroll_offset,
    uint16_t max_count, const char *title,
    void (*cb)(uint16_t, uint16_t, void *), bool highlight,
    bool refresh);

int ui_scroll_list_menu(void *ud, uint16_t max_count,
    uint16_t *scroll_offset, const char *title,
    void (*cb)(uint16_t, uint16_t, void *), bool highlight);

void ui_draw_party_names_header(bool refresh);

// Font stuff
void ui_load_fonts();
bool ui_load_res();
void ui_set_inverse(bool inverse);
void print_wrapped_text(const char *str);
void plot_font_chr(uint8_t chr_index, int i, int line_num, int base);

// Map tiles
void draw_map_tile(uint16_t tile_id, int x, int y);
void draw_map_center_tile();
void build_map_display();
void redraw_map_view(void);

// Clears out an area on the scratch buffer by setting
// the contents to black (0).
void ui_rect_clear(const struct ui_rect *r);

// Draw the different borders (there are 5)
void draw_borders_0();
void draw_borders_3();
void draw_borders_4();

void draw_borders(int offset);
void draw_day_time();
void ui_refresh_all(void);
int ui_pick_party_member(void);

void ui_draw_party_roster(uint16_t selected, bool hightlight, bool full_refresh);
void ui_party_refresh();
uint16_t ui_get_sprite_overlay(int lookup);
void ui_set_sprite_overlay(int idx, uint16_t val);
void sub_B3DF(int arg);
void sub_47D8(bool refresh_now, bool extra);
void ui_show_picture(int picture);

#ifdef __cplusplus
}
#endif

#endif /* UI_H */
