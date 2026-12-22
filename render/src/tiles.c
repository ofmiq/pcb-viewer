/**
 * @file tiles.c
 * @brief Tiled image rendering and scene management implementation.
 * @ingroup render
 */

#include "tiles.h"

#include <math.h>

#include "render_config.h"

TileRange tiles_visible(double x0, double y0, double x1, double y1, int level_w, int level_h) {
  TileRange r = {0, 0, -1, -1};
  if (x1 <= 0 || y1 <= 0 || x0 >= level_w || y0 >= level_h) {
    return r;
  }

  if (x0 < 0) {
    x0 = 0;
  }
  if (y0 < 0) {
    y0 = 0;
  }
  if (x1 > level_w) {
    x1 = level_w;
  }
  if (y1 > level_h) {
    y1 = level_h;
  }

  r.tx0 = (int)(x0 / TILE_SIZE);
  r.ty0 = (int)(y0 / TILE_SIZE);
  r.tx1 = (int)ceil(x1 / TILE_SIZE) - 1;
  r.ty1 = (int)ceil(y1 / TILE_SIZE) - 1;
  return r;
}

void tile_rect(int tx, int ty, int level_w, int level_h, int* x, int* y, int* w, int* h) {
  *x = tx * TILE_SIZE;
  *y = ty * TILE_SIZE;
  *w = level_w - *x < TILE_SIZE ? level_w - *x : TILE_SIZE;
  *h = level_h - *y < TILE_SIZE ? level_h - *y : TILE_SIZE;
}
