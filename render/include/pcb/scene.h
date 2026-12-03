#ifndef PCB_SCENE_H
#define PCB_SCENE_H

#include <cairo.h>

#include "pcb/view.h"

typedef struct PcbScene PcbScene;

PcbScene* scene_create(const char* cache_dir);
void scene_free(PcbScene* s);

int scene_set_overview(PcbScene* s, const char* path);

/* H maps photo pixels to world pixels (row-major 3x3, divided by H[8]). The perspective part is
 * supported: the photo is redrawn once into a flat picture and clipped by its quad. Returns -1
 * when H is degenerate or the photo does not stay a convex quad. */
int scene_add_layer(PcbScene* s, const char* path, const double H[9]);

void scene_remove_layer(PcbScene* s, int id);
void scene_set_layer_visible(PcbScene* s, int id, int visible);
void scene_set_layer_opacity(PcbScene* s, int id, double alpha);

void scene_set_layer_selected(PcbScene* s, int id, int selected);

void scene_set_layer_order(PcbScene* s, int id, int position);

int scene_layer_at(const PcbScene* s, double wx, double wy);

void scene_get_world_size(const PcbScene* s, double* w, double* h);

long scene_cache_bytes(const PcbScene* s);

void scene_set_fast(PcbScene* s, int fast);

void scene_set_redraw_callback(PcbScene* s, void (*cb)(void* user), void* user);

void scene_draw(PcbScene* s, const PcbView* v, cairo_t* cr, int width, int height);

#endif
