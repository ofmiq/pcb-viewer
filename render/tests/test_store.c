#include <stdio.h>
#include <unistd.h>

#include "store.h"

#define DIR_NAME "test_store_tmp/cache"

static int failures = 0;

static void check(const char* name, long got, long expected) {
  int ok = got == expected;
  if (!ok) {
    failures++;
  }
  printf("%s %s: got %ld, expected %ld\n", ok ? "OK  " : "FAIL", name, got, expected);
}

static cairo_surface_t* make_tile(int w, int h) {
  cairo_surface_t* s = cairo_image_surface_create(CAIRO_FORMAT_RGB24, w, h);
  unsigned char* data = cairo_image_surface_get_data(s);
  int stride = cairo_image_surface_get_stride(s);
  for (int y = 0; y < h; ++y) {
    unsigned int* row = (unsigned int*)(data + y * stride);
    for (int x = 0; x < w; ++x) {
      row[x] = (x * 10 << 16) | (y * 10 << 8) | (x + y);
    }
  }
  cairo_surface_mark_dirty(s);
  return s;
}

static int same_pixels(cairo_surface_t* a, cairo_surface_t* b) {
  int w = cairo_image_surface_get_width(a);
  int h = cairo_image_surface_get_height(a);
  if (w != cairo_image_surface_get_width(b) || h != cairo_image_surface_get_height(b)) {
    return 0;
  }

  unsigned char* da = cairo_image_surface_get_data(a);
  unsigned char* db = cairo_image_surface_get_data(b);
  int sa = cairo_image_surface_get_stride(a);
  int sb = cairo_image_surface_get_stride(b);
  for (int y = 0; y < h; ++y) {
    for (int x = 0; x < w; ++x) {
      unsigned int pa = ((unsigned int*)(da + y * sa))[x] & 0xffffff;
      unsigned int pb = ((unsigned int*)(db + y * sb))[x] & 0xffffff;
      if (pa != pb) {
        return 0;
      }
    }
  }
  return 1;
}

int main(void) {
  TileKey key = {3, 1, 2, 4};
  TileKey other = {3, 0, 0, 0};
  TileKey foreign = {7, 0, 0, 0};

  cairo_surface_t* tile = make_tile(20, 10);
  check("save", store_save(DIR_NAME, key, tile), 0);

  cairo_surface_t* back = store_load(DIR_NAME, key);
  check("load", back != NULL, 1);
  if (back) {
    check("same pixels", same_pixels(tile, back), 1);
  }
  cairo_surface_destroy(back);

  check("missing tile", store_load(DIR_NAME, other) == NULL, 1);

  char path[600];
  store_tile_path(path, sizeof(path), DIR_NAME, other);
  FILE* f = fopen(path, "wb");
  fputs("garbage", f);
  fclose(f);
  check("broken file", store_load(DIR_NAME, other) == NULL, 1);

  store_save(DIR_NAME, foreign, tile);
  store_remove_owner(DIR_NAME, 3);
  check("owner removed", store_load(DIR_NAME, key) == NULL, 1);
  cairo_surface_t* kept = store_load(DIR_NAME, foreign);
  check("other owner stays", kept != NULL, 1);
  cairo_surface_destroy(kept);

  check("no dir", store_make_dir("test_store_tmp/cache/a/b"), 0);
  check("dir twice", store_make_dir("test_store_tmp/cache/a/b"), 0);

  store_remove_owner(DIR_NAME, 7);
  rmdir("test_store_tmp/cache/a/b");
  rmdir("test_store_tmp/cache/a");
  rmdir("test_store_tmp/cache");
  rmdir("test_store_tmp");
  check("clean up", access("test_store_tmp", F_OK), -1);

  cairo_surface_destroy(tile);
  if (failures) {
    printf("%d FAILED\n", failures);
  } else {
    printf("all tests passed\n");
  }
  return failures != 0;
}
