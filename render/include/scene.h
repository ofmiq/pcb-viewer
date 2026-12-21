#ifndef PCB_SCENE_H
#define PCB_SCENE_H

#include <cairo.h>

#include "loader.h"
#include "picture.h"
#include "view.h"

typedef struct {
  int id;
  Picture* picture;
  cairo_matrix_t matrix;
  int visible;
  double opacity;
  int selected;
  int perspective;
  double quad[8];
} Layer;

typedef struct {
  char* cache_dir;
  TileCache* cache;
  Loader* loader;
  int fast;
  Picture* overview;
  Layer* layers;
  int layer_count;
  int next_id;
} PcbScene;

PcbScene* scene_create(const char* cache_dir);
void scene_free(PcbScene* s);

Picture* scene_prepare_overview(const char* path);
void scene_commit_overview(PcbScene* s, Picture* picture);
int scene_set_overview(PcbScene* s, const char* path);

int scene_prepare_layer(const char* path, const double H[9], int owner, Layer* out);
int scene_prepare_layer_blended(const char* path, const char* overview_path, const double H[9], int owner, Layer* out);
int scene_commit_layer(PcbScene* s, Layer* prepared);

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
