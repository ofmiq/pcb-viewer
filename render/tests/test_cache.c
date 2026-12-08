#include <stdio.h>

#include "cache.h"

static int failures = 0;

static void check(const char* name, long got, long expected) {
  int ok = got == expected;
  if (!ok) {
    failures++;
  }
  printf("%s %s: got %ld, expected %ld\n", ok ? "OK  " : "FAIL", name, got, expected);
}

static cairo_surface_t* tile(void) {
  return cairo_image_surface_create(CAIRO_FORMAT_RGB24, 10, 10);
}

int main(void) {
  TileKey a = {0, 0, 0, 0};
  TileKey b = {0, 0, 1, 0};
  TileKey c = {0, 0, 2, 0};
  TileKey other = {5, 0, 0, 0};

  TileCache* cache = cache_create(1000);
  check("empty", cache_get(cache, a) == NULL, 1);

  cache_put(cache, a, tile());
  cache_put(cache, b, tile());
  check("two tiles", cache_bytes(cache), 800);

  cache_get(cache, a);
  cache_put(cache, c, tile());
  check("still two tiles", cache_bytes(cache), 800);
  check("b is gone", cache_get(cache, b) == NULL, 1);
  check("a stays", cache_get(cache, a) != NULL, 1);
  check("c stays", cache_get(cache, c) != NULL, 1);

  cairo_surface_t* new_a = tile();
  cache_put(cache, a, new_a);
  check("same key", cache_bytes(cache), 800);
  check("same key new surface", cache_get(cache, a) == new_a, 1);

  cache_put(cache, other, tile());
  cache_remove_owner(cache, 0);
  check("remove owner", cache_bytes(cache), 400);
  check("other owner stays", cache_get(cache, other) != NULL, 1);
  cache_free(cache);

  TileCache* tiny = cache_create(100);
  cache_put(tiny, a, tile());
  check("too big stays", cache_get(tiny, a) != NULL, 1);
  cache_put(tiny, b, tile());
  check("only newest", cache_bytes(tiny), 400);
  check("old one is gone", cache_get(tiny, a) == NULL, 1);
  cache_free(tiny);

  if (failures) {
    printf("%d FAILED\n", failures);
  } else {
    printf("all tests passed\n");
  }
  return failures != 0;
}
