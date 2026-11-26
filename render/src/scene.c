#include "pcb/scene.h"

#include <stdlib.h>

#include "image.h"
#include "pcb/image_surface.h"

typedef struct {
  cairo_surface_t* surface;
  cairo_matrix_t matrix;  // photo pixels -> world pixels
} Layer;

struct PcbScene {
  cairo_surface_t* overview;
  Layer* layers;
  int layer_count;
};

PcbScene* scene_create(void) {
  return calloc(1, sizeof(PcbScene));
}

void scene_free(PcbScene* s) {
  if (s == NULL) return;
  if (s->overview != NULL) cairo_surface_destroy(s->overview);
  for (int i = 0; i < s->layer_count; i++) {
    cairo_surface_destroy(s->layers[i].surface);
  }
  free(s->layers);
  free(s);
}

int scene_set_overview(PcbScene* s, const char* path) {
  if (s == NULL || path == NULL) return -1;

  PcbImage* img = image_load(path);
  if (img == NULL) return -1;

  cairo_surface_t* surface = pcb_image_to_cairo_surface(img);
  image_free(img);
  if (surface == NULL) return -1;

  // old overview stays if loading failed
  if (s->overview != NULL) cairo_surface_destroy(s->overview);
  s->overview = surface;
  return 0;
}

int scene_add_layer(PcbScene* s, const char* path, const double H[9]) {
  if (s == NULL || path == NULL || H == NULL) return -1;
  if (H[0] * H[4] - H[1] * H[3] == 0) return -1;  // can't be inverted

  PcbImage* img = image_load(path);
  if (img == NULL) return -1;

  cairo_surface_t* surface = pcb_image_to_cairo_surface(img);
  image_free(img);
  if (surface == NULL) return -1;

  Layer* bigger = realloc(s->layers, (s->layer_count + 1) * sizeof(Layer));
  if (bigger == NULL) {
    cairo_surface_destroy(surface);
    return -1;
  }
  s->layers = bigger;

  Layer* layer = &s->layers[s->layer_count];
  layer->surface = surface;
  // cairo wants (xx, yx, xy, yy, x0, y0)
  cairo_matrix_init(&layer->matrix, H[0], H[3], H[1], H[4], H[2], H[5]);
  return s->layer_count++;
}

void scene_get_world_size(const PcbScene* s, double* w, double* h) {
  *w = 0;
  *h = 0;
  if (s == NULL || s->overview == NULL) return;
  *w = cairo_image_surface_get_width(s->overview);
  *h = cairo_image_surface_get_height(s->overview);
}

static void draw_surface(cairo_t* cr, cairo_surface_t* surface, double scale) {
  cairo_set_source_surface(cr, surface, 0, 0);
  if (scale >= 2) {
    cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_NEAREST);
  }
  cairo_paint(cr);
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
    draw_surface(cr, s->overview, v->scale);
  }

  for (int i = 0; i < s->layer_count; i++) {
    cairo_save(cr);
    cairo_transform(cr, &s->layers[i].matrix);
    draw_surface(cr, s->layers[i].surface, v->scale);
    cairo_restore(cr);
  }

  cairo_restore(cr);
}
