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

#include "services.h"

// 0x00 (Services)
static struct npc_service doc_marino = {
  .name = "Doc Marino.",
  .anim_id = 6,
  .count = 6,
  .services = {
    { "Heal", 2, 0, 5 },
    { "Learn Doctor Skill", 5, 11, 1000 },
    { "Cure Poison", 7, 0, 20 },
    { "Cure Rad Sickness", 7, 1, 30 },
    { "Cure Rabies", 7, 2, 40 },
    { "Cure Venom", 7, 3, 50 }
  }
};

// 0xEC (Services)
static struct npc_service doc_brewhoe = {
  .name = "Doc Brewhoe's",
  .anim_id = 12,
  .count = 7,
  .services = {
    { "Heal", 2, 0, 7 },
    { "Learn Medic", 5, 0, 1500 },
    { "Learn Folk Medicine", 5, 4, 2000 },
    { "Cure Poison", 7, 0, 70 },
    { "Cure Rad Sickness", 7, 1, 80 },
    { "Cure Rabies", 7, 2, 90 },
    { "Cure Venom", 7, 3, 100 }
  }
};

// 0x1F8 (Services)
static struct npc_service doc_demedici = {
  .name = "Dr DeMedici",
  .anim_id = 15,
  .count = 6,
  .services = {
    { "Healing", 2, 0, 0 },
    { "Cure Poison", 7, 0, 0 },
    { "Cure Rad Fever", 7, 1, 0 },
    { "Cure Rabies", 7, 2, 0 },
    { "Cure Venom", 7, 3, 0 },
    { "Cure Mutation", 7, 7, 0 }
  }
};

struct npc_service *npc_services[] = {
  &doc_marino,
  &doc_brewhoe,
  &doc_demedici
};

struct npc_service *service_get_by_npc(int service_num)
{
  return npc_services[service_num];
}

