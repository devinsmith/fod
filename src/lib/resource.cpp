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

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>

#include <err.h>

#include "lib/compress.h"
#include "resource.h"
#include "sha1.h"

struct resource *tile_res;

// DSEG:0x37E8
struct resource *hds_res;

static bool check_file(const char *filename, const char *hash)
{
  unsigned char *bytes = NULL;

  FILE *fp = fopen(filename, "rb");
  if (fp == NULL) {
    fprintf(stderr, "Failed to open file '%s' for reading. Can't proceed.\n",
        filename);
    return false;
  }

  fseek(fp, 0, SEEK_END);
  long filesize = ftell(fp);
  if (filesize == -1) {
    fprintf(stderr, "Failed to find file size for file %s. Can't proceed.\n",
        filename);
    fclose(fp);
    return false;
  }
  rewind(fp);

  if (filesize > 0xFFFF) {
    fprintf(stderr, "File %s is likely too large (%zu bytes). Can't proceed.\n",
        filename, filesize);
    fclose(fp);
    return false;
  }

  /* Skip hash check */
  if (hash == NULL) {
    fclose(fp);
    return true;
  }

  bytes = (unsigned char *)malloc(filesize);

  size_t tb = 0;
  while (!feof(fp)) {
    tb += fread(bytes + tb, 1, BUFSIZ, fp);
  }

  if (tb != (size_t)filesize) {
    fprintf(stderr, "Failed to read all of file '%s'. "
        "Read %zu out of %zu bytes. Can't proceed.\n", filename, tb, filesize);
    free(bytes);
    fclose(fp);
    return false;
  }

  // Sha1
  char digest[SHA1_DIGEST_STRING_LENGTH];
  SHA1_CTX sha1_ctx;
  SHA1Init(&sha1_ctx);
  SHA1Update(&sha1_ctx, bytes, filesize);
  SHA1End(&sha1_ctx, digest);

  if (strcmp(digest, hash) != 0) {
    fprintf(stderr, "File %s has hash mismatch. Expected %s, Actual %s\n",
        filename, hash, digest);
    free(bytes);
    fclose(fp);
    return false;
  }

  if (fp != NULL) {
    fclose(fp);
  }
  if (bytes != NULL) {
    free(bytes);
  }
  return true;
}

static bool check_files()
{
  return
    check_file("disk1", NULL) &&
    check_file("tpict", "b9dfccb6e084458e321aa866b1ce52e9aba0a040") &&
    check_file("borders", "ace004a244b9f55039e55092ec802869c544008f") &&
    check_file("gani", "ee540a8ab0fcdc9172fac79fcc0d09a0979bdfe9") &&
    check_file("font", "acc08c29b1df9d4049d8c2b28b69e3897e5779a1") &&
    check_file("tiles", "3a3b9d2e46f7869b0e60750191a6af68a784d7db") &&
    check_file("hdspct", "5660bbe471c75b76800656e5652d5b41f2546d00");
}

struct resource *resource_load(enum resource_file rfile, long offset, size_t sz)
{
  const char *fname = NULL;
  bool compressed = false;

  switch (rfile) {
  case RESOURCE_TITLE:
    fname = "tpict";
    compressed = true;
    break;
  case RESOURCE_GANI:
    fname = "gani";
    compressed = true;
    break;
  case RESOURCE_TILES:
    fname = "tiles";
    compressed = true;
    break;
  case RESOURCE_BORDERS:
    fname = "borders";
    break;
  case RESOURCE_HDSPCT:
    fname = "hdspct";
    break;
  case RESOURCE_FPICT:
    fname = "fpict";
    compressed = true;
    break;
  case RESOURCE_DPICT:
    fname = "dpict";
    compressed = true;
    break;
  case RESOURCE_KPICT:
    fname = "kpict";
    compressed = true;
    break;
  case RESOURCE_EPICT:
    fname = "epict";
    compressed = true;
  default:
    break;
  }

  if (fname == NULL) {
    return NULL;
  }

  FILE *fp = fopen(fname, "rb");
  if (fp == NULL) {
    errx(1, "couldn't open %s", fname);
  }

  if (offset > 0) {
    fseek(fp, offset, SEEK_SET);
  } else {
    fseek(fp, 0, SEEK_END);
    sz = ftell(fp);
    fseek(fp, 0, SEEK_SET);
  }

  unsigned char *data = (unsigned char *)malloc(sz);
  if (data == NULL) {
    errx(1, "no memory");
  }

  size_t tb = 0;
  while (tb < sz) {
    size_t bytes = sz > 1024 ? 1024 : sz;
    tb += fread(data + tb, 1, bytes, fp);
  }

  fclose(fp);

  struct resource* res = (struct resource *)malloc(sizeof(struct resource));

  if (compressed) {
    uint16_t low_bytes = *(uint16_t *)data;
    uint16_t high_bytes = *(uint16_t *)(data+ 2);
    uint32_t uncompressed_size = (high_bytes << 16) + low_bytes;

    double pct_inc = ((double)(uncompressed_size - sz) / (double)sz) * 100.0;

    printf("Decompressing %s from %zu to %d bytes (%.0f%%)\n", fname, sz,
        uncompressed_size, pct_inc);

    unsigned char *dest = (unsigned char *)malloc(uncompressed_size);

    decompress(data + 4, dest, uncompressed_size);
    free(data);

    // After decompressing, we can get rid of the compressed copy, and
    // store the data directly into the resource.
    res->len = uncompressed_size;
    // move pointer
    res->bytes = dest;
  } else {
    res->bytes = data;
    res->len = sz;
  }

  return res;
}

bool rm_init()
{
  return check_files();
}

void resource_release(struct resource *res)
{
  if (res != NULL) {
    free(res->bytes);
  }
  free(res);
}

// KEH: seg000:0x0444
void read_file(const char *file, uint8_t *buffer, uint16_t size)
{
  FILE *fp = fopen(file, "rb");
  fread(buffer, 1, size, fp);
  fclose(fp);
}

// KEH: seg000:0x03BF
int indexed_record_rw(const char *filename, uint8_t *dest_buffer,
    uint8_t index, unsigned char *offset_table, bool write)
{
  FILE *fp = fopen(filename, write ? "r+b" : "rb");
  if (fp == NULL) {
    fprintf(stderr, "Failed to open: %s\n", filename);
    return 0;
  }

  uint16_t bx = index << 1;
  uint16_t *si = (uint16_t *)offset_table;
  uint16_t table_entry = si[bx];
  uint32_t file_offset = table_entry << 4;
  uint16_t data_size = si[bx + 1];

  printf("%s: Transferring %s (%d bytes) at 0x%04X offset\n", __func__,
      filename, data_size, file_offset);

  fseek(fp, file_offset, SEEK_SET);
  if (write) {
    fwrite(dest_buffer, 1, data_size, fp);
  } else {
    fread(dest_buffer, 1, data_size, fp);
  }

  fclose(fp);

  return data_size;
}
