/**
 * @file scene.c
 * @brief Tiled image rendering and scene management implementation.
 * @ingroup render
 */

#include "scene.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "blend.h"
#include "cache.h"
#include "image.h"
#include "image_surface.h"
#include "pyramid.h"
#include "store.h"
#include "tiles.h"
#include "warp.h"

PcbScene* scene_create(const char* cache_dir) {
  PcbScene* s = calloc(1, sizeof(PcbScene));
  if (s == NULL) {
    return NULL;
  }

  s->cache = cache_create(CACHE_BYTES);
  if (s->cache == NULL) {
    free(s);
    return NULL;
  }

  if (cache_dir != NULL && store_make_dir(cache_dir) == 0) {
    s->cache_dir = malloc(strlen(cache_dir) + 1);
    if (s->cache_dir != NULL) {
      strcpy(s->cache_dir, cache_dir);
    }
  }
  return s;
}

void scene_free(PcbScene* s) {
  if (s == NULL) {
    return;
  }
  loader_free(s->loader);
  picture_free(s->overview);
  for (int i = 0; i < s->layer_count; ++i) {
    picture_free(s->layers[i].picture);
  }
  free(s->layers);
  cache_free(s->cache);
  free(s->cache_dir);
  free(s);
}

Picture* scene_prepare_overview(const char* path) {
  if (path == NULL) {
    return NULL;
  }
  PcbImage* img = image_load(path);
  if (img == NULL) {
    return NULL;
  }
  cairo_surface_t* surface = pcb_image_to_cairo_surface(img);
  image_free(img);
  if (surface == NULL) {
    return NULL;
  }
  return picture_create(surface, OVERVIEW_OWNER, NULL);
}

void scene_commit_overview(PcbScene* s, Picture* picture) {
  if (s == NULL || picture == NULL) {
    return;
  }
  if (s->loader != NULL) {
    loader_cancel_owner(s->loader, OVERVIEW_OWNER);
  }
  picture_free(s->overview);
  cache_remove_owner(s->cache, OVERVIEW_OWNER);
  s->overview = picture;
  picture_enable_disk(picture, s->cache_dir);
}

int scene_set_overview(PcbScene* s, const char* path) {
  if (s == NULL) {
    return -1;
  }
  Picture* picture = scene_prepare_overview(path);
  if (picture == NULL) {
    return -1;
  }
  scene_commit_overview(s, picture);
  return 0;
}

static int photo_width(const Layer* layer) { return picture_level_width(layer->picture, 0); }

static int photo_height(const Layer* layer) { return picture_level_height(layer->picture, 0); }

static int find_layer(const PcbScene* s, int id) {
  for (int i = 0; i < s->layer_count; ++i) {
    if (s->layers[i].id == id) {
      return i;
    }
  }
  return -1;
}

int scene_prepare_layer_blended(const char* path, const char* overview_path, const double H[9],
                                int owner, Layer* out) {
  if (path == NULL || H == NULL || out == NULL) {
    return 0;
  }
  if (H[8] == 0) {
    return 0;
  }

  double h[9];
  for (int i = 0; i < 9; ++i) {
    h[i] = H[i] / H[8];
  }

  int perspective = !warp_is_affine(h);
  if (!perspective && h[0] * h[4] - h[1] * h[3] == 0) {
    return 0;
  }

  PcbImage* img = image_load(path);
  if (img == NULL) {
    return 0;
  }

  cairo_surface_t* surface = pcb_image_to_cairo_surface(img);
  int photo_w = img->width;
  int photo_h = img->height;
  image_free(img);
  if (surface == NULL) {
    return 0;
  }

  cairo_matrix_t matrix;
  double quad[8] = {0};
  if (perspective) {
    cairo_surface_t* warped = NULL;
    if (warp_quad(h, photo_w, photo_h, quad)) {
      warped = warp_surface(surface, h, quad, &matrix);
    }
    cairo_surface_destroy(surface);
    if (warped == NULL) {
      return 0;
    }
    surface = warped;
  } else {
    cairo_matrix_init(&matrix, h[0], h[3], h[1], h[4], h[2], h[5]);
  }

  if (overview_path != NULL) {
    int sw = cairo_image_surface_get_width(surface), sh = cairo_image_surface_get_height(surface);
    cairo_surface_t* rgba = cairo_image_surface_create(CAIRO_FORMAT_ARGB32, sw, sh);
    if (cairo_surface_status(rgba) != CAIRO_STATUS_SUCCESS) {
      cairo_surface_destroy(rgba);
      cairo_surface_destroy(surface);
      return 0;
    }
    cairo_t* cr = cairo_create(rgba);
    cairo_set_source_surface(cr, surface, 0, 0);
    cairo_paint(cr);
    cairo_destroy(cr);
    cairo_surface_destroy(surface);
    cairo_surface_t* overview = NULL;
    if (overview_path != NULL) {
      PcbImage* oi = image_load(overview_path);
      if (oi != NULL) {
        overview = pcb_image_to_cairo_surface(oi);
        image_free(oi);
      }
    }
    blend_detail(rgba, overview, &matrix, perspective ? quad : NULL);
    if (overview != NULL) {
      cairo_surface_destroy(overview);
    }
    surface = rgba;
  }
  Picture* picture = picture_create(surface, owner, NULL);
  if (picture == NULL) {
    return 0;
  }

  out->id = owner;
  out->picture = picture;
  out->matrix = matrix;
  out->visible = 1;
  out->opacity = 1;
  out->selected = 0;
  out->perspective = perspective;
  memcpy(out->quad, quad, sizeof(quad));
  return 1;
}

int scene_prepare_layer(const char* path, const double H[9], int owner, Layer* out) {
  return scene_prepare_layer_blended(path, NULL, H, owner, out);
}

int scene_commit_layer(PcbScene* s, Layer* prepared) {
  if (s == NULL || prepared == NULL || prepared->picture == NULL ||
      find_layer(s, prepared->id) >= 0) {
    return -1;
  }
  Layer* bigger = realloc(s->layers, (s->layer_count + 1) * sizeof(Layer));
  if (bigger == NULL) {
    return -1;
  }
  s->layers = bigger;
  picture_enable_disk(prepared->picture, s->cache_dir);
  s->layers[s->layer_count++] = *prepared;
  prepared->picture = NULL;
  return prepared->id;
}

int scene_add_layer(PcbScene* s, const char* path, const double H[9]) {
  if (s == NULL) {
    return -1;
  }
  Layer layer = {0};
  int id = s->next_id;
  if (!scene_prepare_layer(path, H, id, &layer)) {
    return -1;
  }
  int result = scene_commit_layer(s, &layer);
  picture_free(layer.picture);
  if (result >= 0) {
    s->next_id++;
  }
  return result;
}

void scene_remove_layer(PcbScene* s, int id) {
  int i = find_layer(s, id);
  if (i < 0) {
    return;
  }

  if (s->loader != NULL) {
    loader_cancel_owner(s->loader, id);
  }
  cache_remove_owner(s->cache, id);
  picture_free(s->layers[i].picture);
  memmove(&s->layers[i], &s->layers[i + 1], (s->layer_count - i - 1) * sizeof(Layer));
  s->layer_count--;
}

void scene_set_layer_visible(PcbScene* s, int id, int visible) {
  int i = find_layer(s, id);
  if (i >= 0) {
    s->layers[i].visible = visible;
  }
}

void scene_set_layer_opacity(PcbScene* s, int id, double alpha) {
  int i = find_layer(s, id);
  if (i < 0) {
    return;
  }
  if (alpha < 0) {
    alpha = 0;
  }
  if (alpha > 1) {
    alpha = 1;
  }
  s->layers[i].opacity = alpha;
}

void scene_set_layer_selected(PcbScene* s, int id, int selected) {
  int i = find_layer(s, id);
  if (i >= 0) {
    s->layers[i].selected = selected;
  }
}

void scene_set_layer_order(PcbScene* s, int id, int position) {
  int from = find_layer(s, id);
  if (from < 0) {
    return;
  }
  if (position < 0) {
    position = 0;
  }
  if (position >= s->layer_count) {
    position = s->layer_count - 1;
  }

  Layer moved = s->layers[from];
  if (from < position) {
    memmove(&s->layers[from], &s->layers[from + 1], (position - from) * sizeof(Layer));
  } else {
    memmove(&s->layers[position + 1], &s->layers[position], (from - position) * sizeof(Layer));
  }
  s->layers[position] = moved;
}

static int point_in_quad(const double q[8], double x, double y) {
  int has_positive = 0;
  int has_negative = 0;
  for (int i = 0; i < 4; ++i) {
    int j = (i + 1) % 4;
    double cross =
        (q[2 * j] - q[2 * i]) * (y - q[2 * i + 1]) - (q[2 * j + 1] - q[2 * i + 1]) * (x - q[2 * i]);
    if (cross > 0) {
      has_positive = 1;
    }
    if (cross < 0) {
      has_negative = 1;
    }
  }
  return !(has_positive && has_negative);
}

int scene_layer_at(const PcbScene* s, double wx, double wy) {
  for (int i = s->layer_count - 1; i >= 0; i--) {
    Layer* layer = &s->layers[i];
    if (!layer->visible) {
      continue;
    }

    if (layer->perspective) {
      if (point_in_quad(layer->quad, wx, wy)) {
        return layer->id;
      }
      continue;
    }

    cairo_matrix_t inverse = layer->matrix;
    if (cairo_matrix_invert(&inverse) != CAIRO_STATUS_SUCCESS) {
      continue;
    }
    double x = wx;
    double y = wy;
    cairo_matrix_transform_point(&inverse, &x, &y);

    if (x >= 0 && x < photo_width(layer) && y >= 0 && y < photo_height(layer)) {
      return layer->id;
    }
  }
  return -1;
}

void scene_set_fast(PcbScene* s, int fast) {
  if (s != NULL) {
    s->fast = fast;
  }
}

void scene_set_redraw_callback(PcbScene* s, void (*cb)(void* user), void* user) {
  if (s == NULL) {
    return;
  }
  loader_free(s->loader);
  s->loader = cb == NULL ? NULL : loader_create(cb, user);
}

long scene_cache_bytes(const PcbScene* s) { return cache_bytes(s->cache); }

void scene_get_world_size(const PcbScene* s, double* w, double* h) {
  *w = 0;
  *h = 0;
  if (s == NULL || s->overview == NULL) {
    return;
  }
  *w = picture_level_width(s->overview, 0);
  *h = picture_level_height(s->overview, 0);
}

static void paint_tile(cairo_t* cr, cairo_surface_t* tile, int x0, int y0, double scale, int fast) {
  cairo_set_source_surface(cr, tile, x0, y0);
  cairo_pattern_set_extend(cairo_get_source(cr), CAIRO_EXTEND_PAD);
  if (scale >= 2) {
    cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_NEAREST);
  } else if (fast) {
    cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_FAST);
  }
  cairo_paint(cr);
}

static void draw_fallback(cairo_t* cr, PcbScene* s, const Picture* p, TileKey key) {
  int last = picture_level_count(p) - 1;
  int rx, ry, rw, rh;
  tile_rect(key.tx, key.ty, picture_level_width(p, key.level), picture_level_height(p, key.level),
            &rx, &ry, &rw, &rh);
  for (int level = key.level + 1; level <= last; ++level) {
    int shift = level - key.level;
    TileKey coarse = {key.owner, level, key.tx >> shift, key.ty >> shift};
    cairo_surface_t* tile = cache_get(s->cache, coarse);
    if (tile == NULL) {
      continue;
    }
    int x0, y0, x1, y1;
    picture_tile_bounds(p, level, coarse.tx, coarse.ty, &x0, &y0, &x1, &y1);
    cairo_save(cr);
    cairo_set_antialias(cr, CAIRO_ANTIALIAS_NONE);
    cairo_rectangle(cr, rx, ry, rw, rh);
    cairo_clip(cr);
    cairo_scale(cr, 1 << shift, 1 << shift);
    paint_tile(cr, tile, x0, y0, 1, s->fast);
    cairo_restore(cr);
    return;
  }
  if (last > key.level) {
    TileKey whole = {key.owner, last, 0, 0};
    loader_request(s->loader, p, whole);
  }
}

static void draw_picture(cairo_t* cr, PcbScene* s, const Picture* p, double scale, double alpha) {
  int level = pyramid_pick_level(picture_level_count(p), scale);
  double zoom = 1 << level;

  cairo_save(cr);
  cairo_scale(cr, zoom, zoom);

  double x0, y0, x1, y1;
  cairo_clip_extents(cr, &x0, &y0, &x1, &y1);
  TileRange r =
      tiles_visible(x0, y0, x1, y1, picture_level_width(p, level), picture_level_height(p, level));

  if (alpha < 1) {
    cairo_push_group(cr);
  }

  if (s->loader != NULL) {
    for (int ty = r.ty0; ty <= r.ty1; ++ty) {
      for (int tx = r.tx0; tx <= r.tx1; ++tx) {
        TileKey key = {picture_owner(p), level, tx, ty};
        if (cache_get(s->cache, key) != NULL) {
          continue;
        }
        loader_request(s->loader, p, key);
        draw_fallback(cr, s, p, key);
      }
    }
  }

  for (int ty = r.ty0; ty <= r.ty1; ++ty) {
    for (int tx = r.tx0; tx <= r.tx1; ++tx) {
      TileKey key = {picture_owner(p), level, tx, ty};
      cairo_surface_t* tile = cache_get(s->cache, key);
      if (tile == NULL && s->loader == NULL) {
        tile = picture_get_tile(p, key);
        if (tile != NULL) {
          cache_put(s->cache, key, tile);
        }
      }
      if (tile == NULL) {
        continue;
      }

      int tx0, ty0, tx1, ty1;
      picture_tile_bounds(p, level, tx, ty, &tx0, &ty0, &tx1, &ty1);
      int rx, ry, rw, rh;
      tile_rect(tx, ty, picture_level_width(p, level), picture_level_height(p, level), &rx, &ry,
                &rw, &rh);
      cairo_save(cr);
      cairo_set_antialias(cr, CAIRO_ANTIALIAS_NONE);
      cairo_rectangle(cr, rx, ry, rw, rh);
      cairo_clip(cr);
      paint_tile(cr, tile, tx0, ty0, scale, s->fast);
      cairo_restore(cr);
    }
  }

  if (alpha < 1) {
    cairo_pop_group_to_source(cr);
    cairo_paint_with_alpha(cr, alpha);
  }
  cairo_restore(cr);
}

static void take_loaded_tiles(PcbScene* s) {
  if (s->loader == NULL) {
    return;
  }

  TileKey key;
  cairo_surface_t* tile;
  while ((tile = loader_take(s->loader, &key)) != NULL) {
    cache_put(s->cache, key, tile);
  }
}

static double layer_scale(const Layer* layer, const PcbView* v) {
  const cairo_matrix_t* m = &layer->matrix;
  return v->scale * sqrt(fabs(m->xx * m->yy - m->xy * m->yx));
}

static void draw_frame(cairo_t* cr, const Layer* layer) {
  double width = 3;
  double dy = 0;
  cairo_device_to_user_distance(cr, &width, &dy);

  cairo_rectangle(cr, 0, 0, photo_width(layer), photo_height(layer));
  cairo_set_line_width(cr, width);
  cairo_set_source_rgb(cr, 1, 0.8, 0);
  cairo_stroke(cr);
}

static void add_quad_path(cairo_t* cr, const double q[8]) {
  cairo_move_to(cr, q[0], q[1]);
  for (int i = 1; i < 4; ++i) {
    cairo_line_to(cr, q[2 * i], q[2 * i + 1]);
  }
  cairo_close_path(cr);
}

static void draw_quad_frame(cairo_t* cr, const double q[8]) {
  double width = 3;
  double dy = 0;
  cairo_device_to_user_distance(cr, &width, &dy);

  add_quad_path(cr, q);
  cairo_set_line_width(cr, width);
  cairo_set_source_rgb(cr, 1, 0.8, 0);
  cairo_stroke(cr);
}

static int layer_on_screen(const Layer* layer, const PcbView* v, int width, int height) {
  double w = photo_width(layer);
  double h = photo_height(layer);
  double xs[4] = {0, w, 0, w};
  double ys[4] = {0, 0, h, h};

  double min_x = 0, min_y = 0, max_x = 0, max_y = 0;
  for (int i = 0; i < 4; ++i) {
    cairo_matrix_transform_point(&layer->matrix, &xs[i], &ys[i]);
    if (i == 0 || xs[i] < min_x) {
      min_x = xs[i];
    }
    if (i == 0 || xs[i] > max_x) {
      max_x = xs[i];
    }
    if (i == 0 || ys[i] < min_y) {
      min_y = ys[i];
    }
    if (i == 0 || ys[i] > max_y) {
      max_y = ys[i];
    }
  }
  return view_sees_rect(v, width, height, min_x, min_y, max_x, max_y);
}

void scene_draw(PcbScene* s, const PcbView* v, cairo_t* cr, int width, int height) {
  take_loaded_tiles(s);

  cairo_save(cr);

  cairo_rectangle(cr, 0, 0, width, height);
  cairo_clip(cr);
  cairo_set_source_rgb(cr, 0.15, 0.15, 0.15);
  cairo_paint(cr);

  cairo_translate(cr, v->tx, v->ty);
  cairo_scale(cr, v->scale, v->scale);

  if (s->overview != NULL) {
    draw_picture(cr, s, s->overview, v->scale, 1);
  }

  for (int i = 0; i < s->layer_count; ++i) {
    if (!s->layers[i].visible) {
      continue;
    }
    if (!layer_on_screen(&s->layers[i], v, width, height)) {
      continue;
    }
    cairo_save(cr);
    if (s->layers[i].perspective) {
      add_quad_path(cr, s->layers[i].quad);
      cairo_clip(cr);
    }
    cairo_transform(cr, &s->layers[i].matrix);
    draw_picture(cr, s, s->layers[i].picture, layer_scale(&s->layers[i], v), s->layers[i].opacity);
    cairo_restore(cr);
  }

  for (int i = 0; i < s->layer_count; ++i) {
    if (!s->layers[i].visible || !s->layers[i].selected) {
      continue;
    }
    if (!layer_on_screen(&s->layers[i], v, width, height)) {
      continue;
    }
    cairo_save(cr);
    if (s->layers[i].perspective) {
      draw_quad_frame(cr, s->layers[i].quad);
    } else {
      cairo_transform(cr, &s->layers[i].matrix);
      draw_frame(cr, &s->layers[i]);
    }
    cairo_restore(cr);
  }

  cairo_restore(cr);
}
