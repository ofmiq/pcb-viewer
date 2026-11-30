#include "pcb/scene.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "image.h"
#include "pcb/image_surface.h"
#include "pcb/pyramid.h"
#include "pcb/tiles.h"

typedef struct {
  int id;
  PcbPyramid* pyramid;
  cairo_matrix_t matrix;  // photo pixels -> world pixels
  int visible;
  double opacity;
  int selected;
} Layer;

struct PcbScene {
  PcbPyramid* overview;
  Layer* layers;  // bottom layer first
  int layer_count;
  int next_id;
};

PcbScene* scene_create(void) {
  return calloc(1, sizeof(PcbScene));
}

void scene_free(PcbScene* s) {
  if (s == NULL) return;
  pyramid_free(s->overview);
  for (int i = 0; i < s->layer_count; i++) {
    pyramid_free(s->layers[i].pyramid);
  }
  free(s->layers);
  free(s);
}

int scene_set_overview(PcbScene* s, const char* path) {
  if (s == NULL || path == NULL) return -1;

  PcbImage* img = image_load(path);
  if (img == NULL) return -1;

  PcbPyramid* pyramid = pyramid_create(pcb_image_to_cairo_surface(img));
  image_free(img);
  if (pyramid == NULL) return -1;

  // old overview stays if loading failed
  pyramid_free(s->overview);
  s->overview = pyramid;
  return 0;
}

// original size of the photo
static int photo_width(const Layer* layer) {
  return cairo_image_surface_get_width(pyramid_get_level(layer->pyramid, 0));
}

static int photo_height(const Layer* layer) {
  return cairo_image_surface_get_height(pyramid_get_level(layer->pyramid, 0));
}

// index of the layer with this id, -1 if there is none
static int find_layer(const PcbScene* s, int id) {
  for (int i = 0; i < s->layer_count; i++) {
    if (s->layers[i].id == id) return i;
  }
  return -1;
}

int scene_add_layer(PcbScene* s, const char* path, const double H[9]) {
  if (s == NULL || path == NULL || H == NULL) return -1;
  if (H[0] * H[4] - H[1] * H[3] == 0) return -1;  // can't be inverted

  PcbImage* img = image_load(path);
  if (img == NULL) return -1;

  PcbPyramid* pyramid = pyramid_create(pcb_image_to_cairo_surface(img));
  image_free(img);
  if (pyramid == NULL) return -1;

  Layer* bigger = realloc(s->layers, (s->layer_count + 1) * sizeof(Layer));
  if (bigger == NULL) {
    pyramid_free(pyramid);
    return -1;
  }
  s->layers = bigger;

  Layer* layer = &s->layers[s->layer_count];
  layer->id = s->next_id;
  layer->pyramid = pyramid;
  // cairo wants (xx, yx, xy, yy, x0, y0)
  cairo_matrix_init(&layer->matrix, H[0], H[3], H[1], H[4], H[2], H[5]);
  layer->visible = 1;
  layer->opacity = 1;

  s->layer_count++;
  return s->next_id++;
}

void scene_remove_layer(PcbScene* s, int id) {
  int i = find_layer(s, id);
  if (i < 0) return;

  pyramid_free(s->layers[i].pyramid);
  memmove(&s->layers[i], &s->layers[i + 1], (s->layer_count - i - 1) * sizeof(Layer));
  s->layer_count--;
}

void scene_set_layer_visible(PcbScene* s, int id, int visible) {
  int i = find_layer(s, id);
  if (i >= 0) s->layers[i].visible = visible;
}

void scene_set_layer_opacity(PcbScene* s, int id, double alpha) {
  int i = find_layer(s, id);
  if (i < 0) return;
  if (alpha < 0) alpha = 0;
  if (alpha > 1) alpha = 1;
  s->layers[i].opacity = alpha;
}

void scene_set_layer_selected(PcbScene* s, int id, int selected) {
  int i = find_layer(s, id);
  if (i >= 0) s->layers[i].selected = selected;
}

void scene_set_layer_order(PcbScene* s, int id, int position) {
  int from = find_layer(s, id);
  if (from < 0) return;
  if (position < 0) position = 0;
  if (position >= s->layer_count) position = s->layer_count - 1;

  Layer moved = s->layers[from];
  if (from < position) {
    memmove(&s->layers[from], &s->layers[from + 1], (position - from) * sizeof(Layer));
  } else {
    memmove(&s->layers[position + 1], &s->layers[position], (from - position) * sizeof(Layer));
  }
  s->layers[position] = moved;
}

int scene_layer_at(const PcbScene* s, double wx, double wy) {
  for (int i = s->layer_count - 1; i >= 0; i--) {
    Layer* layer = &s->layers[i];
    if (!layer->visible) continue;

    // world point -> photo pixel
    cairo_matrix_t inverse = layer->matrix;
    if (cairo_matrix_invert(&inverse) != CAIRO_STATUS_SUCCESS) continue;
    double x = wx;
    double y = wy;
    cairo_matrix_transform_point(&inverse, &x, &y);

    if (x >= 0 && x < photo_width(layer) && y >= 0 && y < photo_height(layer)) {
      return layer->id;
    }
  }
  return -1;
}

void scene_get_world_size(const PcbScene* s, double* w, double* h) {
  *w = 0;
  *h = 0;
  if (s == NULL || s->overview == NULL) return;
  cairo_surface_t* base = pyramid_get_level(s->overview, 0);
  *w = cairo_image_surface_get_width(base);
  *h = cairo_image_surface_get_height(base);
}

// paint one tile, with 1 pixel from the neighbours so there are no seams
static void draw_tile(cairo_t* cr, cairo_surface_t* level, int tx, int ty, double scale) {
  int level_w = cairo_image_surface_get_width(level);
  int level_h = cairo_image_surface_get_height(level);
  int x, y, w, h;
  tile_rect(tx, ty, level_w, level_h, &x, &y, &w, &h);

  int x0 = x > 0 ? x - 1 : 0;
  int y0 = y > 0 ? y - 1 : 0;
  int x1 = x + w < level_w ? x + w + 1 : level_w;
  int y1 = y + h < level_h ? y + h + 1 : level_h;

  // sub surface uses the memory of the level, nothing is copied
  cairo_surface_t* tile = cairo_surface_create_for_rectangle(level, x0, y0, x1 - x0, y1 - y0);
  cairo_set_source_surface(cr, tile, x0, y0);
  if (scale >= 2) {
    cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_NEAREST);
  }
  cairo_paint(cr);
  cairo_surface_destroy(tile);
}

// scale = screen pixels per photo pixel, it decides which level is used
static void draw_pyramid(cairo_t* cr, PcbPyramid* p, double scale, double alpha) {
  int level = pyramid_pick_level(p, scale);
  double zoom = 1 << level;  // one pixel of this level is zoom photo pixels
  cairo_surface_t* surface = pyramid_get_level(p, level);

  cairo_save(cr);
  cairo_scale(cr, zoom, zoom);

  // the part of the level that is in the window
  double x0, y0, x1, y1;
  cairo_clip_extents(cr, &x0, &y0, &x1, &y1);
  TileRange r = tiles_visible(x0, y0, x1, y1, cairo_image_surface_get_width(surface),
                              cairo_image_surface_get_height(surface));

  // tiles overlap, so with alpha they are painted into a group first
  if (alpha < 1) cairo_push_group(cr);
  for (int ty = r.ty0; ty <= r.ty1; ty++) {
    for (int tx = r.tx0; tx <= r.tx1; tx++) {
      draw_tile(cr, surface, tx, ty, scale);
    }
  }
  if (alpha < 1) {
    cairo_pop_group_to_source(cr);
    cairo_paint_with_alpha(cr, alpha);
  }
  cairo_restore(cr);
}

// screen pixels per photo pixel
static double layer_scale(const Layer* layer, const PcbView* v) {
  const cairo_matrix_t* m = &layer->matrix;
  return v->scale * sqrt(fabs(m->xx * m->yy - m->xy * m->yx));
}

// yellow frame around the photo, always 3 screen pixels wide
static void draw_frame(cairo_t* cr, const Layer* layer) {
  double width = 3;
  double dy = 0;
  cairo_device_to_user_distance(cr, &width, &dy);

  cairo_rectangle(cr, 0, 0, photo_width(layer), photo_height(layer));
  cairo_set_line_width(cr, width);
  cairo_set_source_rgb(cr, 1, 0.8, 0);
  cairo_stroke(cr);
}

// is the photo of this layer at least partly in the window
static int layer_on_screen(const Layer* layer, const PcbView* v, int width, int height) {
  double w = photo_width(layer);
  double h = photo_height(layer);
  double xs[4] = {0, w, 0, w};
  double ys[4] = {0, 0, h, h};

  // bounding box of the photo corners in world coordinates
  double min_x = 0, min_y = 0, max_x = 0, max_y = 0;
  for (int i = 0; i < 4; i++) {
    cairo_matrix_transform_point(&layer->matrix, &xs[i], &ys[i]);
    if (i == 0 || xs[i] < min_x) min_x = xs[i];
    if (i == 0 || xs[i] > max_x) max_x = xs[i];
    if (i == 0 || ys[i] < min_y) min_y = ys[i];
    if (i == 0 || ys[i] > max_y) max_y = ys[i];
  }
  return view_sees_rect(v, width, height, min_x, min_y, max_x, max_y);
}

void scene_draw(PcbScene* s, const PcbView* v, cairo_t* cr, int width, int height) {
  cairo_save(cr);

  cairo_rectangle(cr, 0, 0, width, height);
  cairo_clip(cr);
  cairo_set_source_rgb(cr, 0.15, 0.15, 0.15);
  cairo_paint(cr);

  // screen = world * scale + t
  cairo_translate(cr, v->tx, v->ty);
  cairo_scale(cr, v->scale, v->scale);

  if (s->overview != NULL) {
    draw_pyramid(cr, s->overview, v->scale, 1);
  }

  for (int i = 0; i < s->layer_count; i++) {
    if (!s->layers[i].visible) continue;
    if (!layer_on_screen(&s->layers[i], v, width, height)) continue;
    cairo_save(cr);
    cairo_transform(cr, &s->layers[i].matrix);
    draw_pyramid(cr, s->layers[i].pyramid, layer_scale(&s->layers[i], v), s->layers[i].opacity);
    cairo_restore(cr);
  }

  // frames last, so they are on top of all photos
  for (int i = 0; i < s->layer_count; i++) {
    if (!s->layers[i].visible || !s->layers[i].selected) continue;
    if (!layer_on_screen(&s->layers[i], v, width, height)) continue;
    cairo_save(cr);
    cairo_transform(cr, &s->layers[i].matrix);
    draw_frame(cr, &s->layers[i]);
    cairo_restore(cr);
  }

  cairo_restore(cr);
}
