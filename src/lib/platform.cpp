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

#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>

#include "anim.h"
#include "platform.h"
#include "sfx.h"

#ifndef nitems
#define nitems(_a) (sizeof((_a)) / sizeof((_a)[0]))
#endif /* nitems */

static struct plat_driver *sys_ctx = NULL;
static bool sound_enabled = true;

// Only during character creation is lowercase input allowed
// in order to allow proper names. During the game, there's no more
// text input, and input is made usually with single letter commands or
// numbers.
bool g_enable_lowercase_input = false;

#define VGA_WIDTH 320
#define VGA_HEIGHT 200

/* Represents 0xA0000 (0xA000:0000) memory. */
static uint8_t *framebuffer;

static struct key_buffer {
  int buffer[32];
  int head;
  int tail;
  int count;
} vga_keyb;

static int
display_start(int game_width, int game_height)
{
  if ((framebuffer = (unsigned char *)calloc(VGA_WIDTH * VGA_HEIGHT, 1)) == NULL) {
    fprintf(stderr, "Framebuffer could not be allocated.\n");
    return -1;
  }

  return 0;
}

static void
display_end(void)
{
  free(framebuffer);
}

static uint8_t *
get_fb_mem()
{
  return framebuffer;
}

void register_platform_driver(struct plat_driver *driver)
{
  sys_ctx = driver;
}

int vga_initialize(int game_width, int game_height)
{
  vga_keyb.head = 0;
  vga_keyb.tail = 0;
  vga_keyb.count = 0;

  if (sys_ctx != NULL && sys_ctx->initialize != NULL) {
    return sys_ctx->initialize(game_width, game_height);
  }
  return display_start(game_width, game_height);
}

uint8_t* vga_memory()
{
  if (sys_ctx != NULL && sys_ctx->memory != NULL) {
    return sys_ctx->memory();
  }
  return get_fb_mem();
}

void vga_update()
{
  if (sys_ctx != NULL && sys_ctx->update != NULL) {
    sys_ctx->update();
  }
}

bool vga_pollkey(unsigned int ms)
{
  if (sys_ctx != NULL && sys_ctx->pollkey != NULL) {
    return sys_ctx->pollkey(ms);
  }
  return false;
}

uint8_t vga_waitkey()
{
  if (sys_ctx != NULL && sys_ctx->waitkey != NULL) {
    return sys_ctx->waitkey();
  }

  return 0;
}

void vga_end()
{
  if (sys_ctx != NULL && sys_ctx->end != NULL) {
    sys_ctx->end();
  } else {
    display_end();
  }
}

bool vga_poll_events()
{
  if (sys_ctx != NULL && sys_ctx->poll != NULL) {
    return sys_ctx->poll();
  }
  return false;
}

void sys_delay(unsigned int ms)
{
  if (sys_ctx != NULL && sys_ctx->delay != NULL) {
    sys_ctx->delay(ms);
  }
}

uint64_t sys_ticks()
{
  if (sys_ctx != NULL && sys_ctx->ticks_ms != NULL) {
    return sys_ctx->ticks_ms();
  }
  // Default?
  return 0x12345678;
}

void vga_addkey(int key)
{
  if (vga_keyb.count == nitems(vga_keyb.buffer)) {
    return;
  }

  printf("Adding key: 0x%04X\n", key);

  vga_keyb.buffer[vga_keyb.head] = key;
  vga_keyb.head = (vga_keyb.head + 1) % nitems(vga_keyb.buffer);
  vga_keyb.count++;
}

int vga_getkey()
{
  int key;

  if (vga_keyb.count == 0) {
    return 0;
  }

  key = vga_keyb.buffer[vga_keyb.tail];
  vga_keyb.count--;

  vga_keyb.tail = (vga_keyb.tail + 1) % nitems(vga_keyb.buffer);
  return key;
}

// Are there keys in the buffer?
bool vga_peek_key()
{
  return vga_keyb.count != 0;
}

void hw_speaker_set(bool enable)
{
  if (sys_ctx != NULL && sys_ctx->speaker_set != NULL) {
    sys_ctx->speaker_set(enable);
  }
}

void hw_speaker_tone(uint16_t divisor)
{
  if (sys_ctx != NULL && sys_ctx->tone != NULL) {
    sys_ctx->tone(divisor);
  }
}

void hw_pace()
{
  if (sys_ctx != NULL && sys_ctx->pace != NULL) {
    sys_ctx->pace();
  }
}

uint16_t sys_scroll_speed()
{
  if (sys_ctx != NULL && sys_ctx->get_scroll_speed != NULL) {
    return sys_ctx->get_scroll_speed();
  }

  return 0;
}

uint16_t sys_poll_scroll_keys()
{
  if (sys_ctx != NULL && sys_ctx->poll_scroll_keys != NULL) {
    return sys_ctx->poll_scroll_keys();
  }

  return 0;
}

bool sys_kbhit()
{
  if (sys_ctx != nullptr && sys_ctx->kbhit != nullptr) {
    return sys_ctx->kbhit();
  }
  return false;
}

// KEH: seg000:FBE2: Borland C's toupper(). This is ascii only, we don't deal with locale.
static uint8_t toupper_ascii(uint8_t ch)
{
  return (ch >= 'a' && ch <= 'z') ? (uint8_t)(ch - 0x20) : ch;
}

uint8_t sys_readkey(void)
{
  for (;;) {
    // loc_6C74 / loc_6C6B: spin until a key is waiting, calling the
    // idle function each pass. (it is throttled internally to 3 ticks)
    while (!sys_kbhit()) {
      // In FOD, the idle function is a randomize call, but in KEH it's
      // animation update.
      anim_update(false);
    }

    uint8_t ch = sys_getch();
    uint8_t result = 0;

    if (ch != 0) {
      // The toupper_ascii is only done in KEH, but in FOD it
      // is not done in order to allow character creation with mixed case
      // names.
      switch (ch) {
      case 0x0D:
      case 0x20: result = KEY_CONFIRM; break;
      case 0x1B: result = KEY_ESC;     break;
      default:
        result = g_enable_lowercase_input ? ch : toupper_ascii(ch);
        break;
      }
    } else {
      uint8_t scan = sys_getch();       // extended key scancode
      switch (scan) {
      case 0x3B: case 0x3C: case 0x3D:
      case 0x3E: case 0x3F:           // F1-F5 pass through unchanged
        result = scan;
        break;
      case 0x44:                      // F10: toggle sound, never returned
        play_sound(1);
        sound_enabled = (sound_enabled == false);
        hw_speaker_set(sound_enabled);
        play_sound(1);
        play_sound(1);
        break;
      case 0x48: result = KEY_UP;    break;
      case 0x4B: result = KEY_LEFT;  break;
      case 0x4D: result = KEY_RIGHT; break;
      case 0x50: result = KEY_DOWN;  break;
      default:   break;               // F6-F9, Home, PgUp, End, ... ignored
      }
    }

    if (result != 0) {
      return result;
    }
  }
}

// KEH: seg000:0xE08C: BIOS tick count at 18.2065 Hz, low 16 bits only
uint16_t bios_ticks(void)
{
  return (uint16_t)(sys_ticks() * 1193182u / 65536000u);
}

