#include <stdio.h>

#include "pcb/tiles.h"

static int failures = 0;

static void check(const char* name, int got, int expected) {
  int ok = got == expected;
  if (!ok) failures++;
  printf("%s %s: got %d, expected %d\n", ok ? "OK  " : "FAIL", name, got, expected);
}

static void check_range(const char* name, TileRange r, int tx0, int ty0, int tx1, int ty1) {
  check(name, r.tx0 == tx0 && r.ty0 == ty0 && r.tx1 == tx1 && r.ty1 == ty1, 1);
}

int main(void) {
  // level 1200x700 has 3x2 tiles
  check_range("one tile", tiles_visible(0, 0, 100, 100, 1200, 700), 0, 0, 0, 0);
  check_range("two tiles", tiles_visible(500, 0, 520, 10, 1200, 700), 0, 0, 1, 0);
  check_range("exact border", tiles_visible(512, 0, 1024, 10, 1200, 700), 1, 0, 1, 0);
  check_range("everything", tiles_visible(-50, -50, 2000, 2000, 1200, 700), 0, 0, 2, 1);
  check_range("inside last", tiles_visible(1100, 600, 1150, 650, 1200, 700), 2, 1, 2, 1);

  TileRange outside = tiles_visible(2000, 0, 3000, 10, 1200, 700);
  check("outside is empty", outside.tx1 < outside.tx0, 1);
  TileRange above = tiles_visible(0, -30, 100, -10, 1200, 700);
  check("above is empty", above.ty1 < above.ty0, 1);

  int x, y, w, h;
  tile_rect(0, 0, 1200, 700, &x, &y, &w, &h);
  check("tile 0 0", x == 0 && y == 0 && w == 512 && h == 512, 1);
  tile_rect(2, 1, 1200, 700, &x, &y, &w, &h);
  check("last tile", x == 1024 && y == 512 && w == 176 && h == 188, 1);

  if (failures) printf("%d FAILED\n", failures);
  else printf("all tests passed\n");
  return failures != 0;
}
