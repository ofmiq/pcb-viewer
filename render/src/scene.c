#include "pcb/scene.h"

#include <stdlib.h>

#include "image.h"
#include "pcb/image_surface.h"

struct PcbScene {
  cairo_surface_t* overview;
};

PcbScene* scene_create(void) {
  return calloc(1, sizeof(PcbScene));
}

void scene_free(PcbScene* s) {
  if (s == NULL) return;
  if (s->overview != NULL) cairo_surface_destroy(s->overview);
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

void scene_get_world_size(const PcbScene* s, double* w, double* h) {
  *w = 0;
  *h = 0;
  if (s == NULL || s->overview == NULL) return;
  *w = cairo_image_surface_get_width(s->overview);
  *h = cairo_image_surface_get_height(s->overview);
}

void scene_draw(PcbScene* s, const PcbView* v, cairo_t* cr, int width, int height) {
  cairo_save(cr);

  cairo_rectangle(cr, 0, 0, width, height);
  cairo_clip(cr);
  cairo_set_source_rgb(cr, 0.15, 0.15, 0.15);
  cairo_paint(cr);

  if (s->overview != NULL) {
    // screen = world * scale + t
    cairo_translate(cr, v->tx, v->ty);
    cairo_scale(cr, v->scale, v->scale);
    cairo_set_source_surface(cr, s->overview, 0, 0);
    if (v->scale >= 2) {
      cairo_pattern_set_filter(cairo_get_source(cr), CAIRO_FILTER_NEAREST);
    }
    cairo_paint(cr);
  }

  cairo_restore(cr);
}
