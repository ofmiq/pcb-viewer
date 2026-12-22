/**
 * @file picture.c
 * @brief Tiled image rendering and scene management implementation.
 * @ingroup render
 */

#include "picture.h"

#include <stdlib.h>

#include "store.h"
#include "tiles.h"

static cairo_surface_t* make_tile(cairo_surface_t* level, int x, int y, int w, int h) {
  cairo_surface_t* tile = cairo_image_surface_create(cairo_image_surface_get_format(level), w, h);
  if (cairo_surface_status(tile) != CAIRO_STATUS_SUCCESS) {
    cairo_surface_destroy(tile);
    return NULL;
  }

  cairo_t* cr = cairo_create(tile);
  cairo_set_source_surface(cr, level, -x, -y);
  cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_NEAREST);
  cairo_paint(cr);
  cairo_destroy(cr);
  return tile;
}

void picture_tile_bounds(const Picture* p, int level, int tx, int ty, int* x0, int* y0, int* x1,
                         int* y1) {
  int level_w = p->widths[level];
  int level_h = p->heights[level];
  int x, y, w, h;
  tile_rect(tx, ty, level_w, level_h, &x, &y, &w, &h);

  *x0 = x > 0 ? x - 1 : 0;
  *y0 = y > 0 ? y - 1 : 0;
  *x1 = x + w < level_w ? x + w + 1 : level_w;
  *y1 = y + h < level_h ? y + h + 1 : level_h;
}

cairo_surface_t* picture_get_tile(const Picture* p, TileKey key) {
  if (p->pyramid == NULL) {
    return store_load(p->dir, key);
  }

  int x0, y0, x1, y1;
  picture_tile_bounds(p, key.level, key.tx, key.ty, &x0, &y0, &x1, &y1);
  cairo_surface_t* level = pyramid_get_level(p->pyramid, key.level);
  return make_tile(level, x0, y0, x1 - x0, y1 - y0);
}

static int save_all_tiles(const Picture* p) {
  for (int level = 0; level < p->count; ++level) {
    int w = p->widths[level];
    int h = p->heights[level];
    TileRange r = tiles_visible(0, 0, w, h, w, h);

    for (int ty = r.ty0; ty <= r.ty1; ++ty) {
      for (int tx = r.tx0; tx <= r.tx1; ++tx) {
        TileKey key = {p->owner, level, tx, ty};
        cairo_surface_t* tile = picture_get_tile(p, key);
        if (tile == NULL) {
          return 0;
        }
        int saved = store_save(p->dir, key, tile) == 0;
        cairo_surface_destroy(tile);
        if (!saved) {
          return 0;
        }
      }
    }
  }
  return 1;
}

Picture* picture_create(cairo_surface_t* base, int owner, const char* dir) {
  PcbPyramid* pyramid = pyramid_create(base);
  if (pyramid == NULL) {
    return NULL;
  }

  Picture* p = calloc(1, sizeof(Picture));
  if (p == NULL) {
    pyramid_free(pyramid);
    return NULL;
  }
  p->owner = owner;
  p->pyramid = pyramid;
  p->count = pyramid_level_count(pyramid);
  if (p->count > MAX_LEVELS) {
    p->count = MAX_LEVELS;
  }
  for (int i = 0; i < p->count; ++i) {
    cairo_surface_t* level = pyramid_get_level(pyramid, i);
    p->widths[i] = cairo_image_surface_get_width(level);
    p->heights[i] = cairo_image_surface_get_height(level);
  }

  if (dir != NULL) {
    p->dir = dir;
    store_remove_owner(dir, owner);
    if (save_all_tiles(p)) {
      pyramid_free(p->pyramid);
      p->pyramid = NULL;
    } else {
      store_remove_owner(dir, owner);
      p->dir = NULL;
    }
  }
  return p;
}

void picture_enable_disk(Picture* p, const char* dir) {
  if (p == NULL || dir == NULL || p->pyramid == NULL) {
    return;
  }
  p->dir = dir;
  store_remove_owner(dir, p->owner);
  if (save_all_tiles(p)) {
    pyramid_free(p->pyramid);
    p->pyramid = NULL;
  } else {
    store_remove_owner(dir, p->owner);
    p->dir = NULL;
  }
}

void picture_free(Picture* p) {
  if (p == NULL) {
    return;
  }
  if (p->dir != NULL) {
    store_remove_owner(p->dir, p->owner);
  }
  pyramid_free(p->pyramid);
  free(p);
}

int picture_owner(const Picture* p) { return p->owner; }

int picture_level_count(const Picture* p) { return p->count; }

int picture_level_width(const Picture* p, int level) { return p->widths[level]; }

int picture_level_height(const Picture* p, int level) { return p->heights[level]; }
