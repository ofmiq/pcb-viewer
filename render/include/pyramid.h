#ifndef PCB_PYRAMID_H
#define PCB_PYRAMID_H

#include <cairo.h>

#include "render_config.h"

typedef struct {
  cairo_surface_t* levels[MAX_LEVELS];
  int count;
} PcbPyramid;

PcbPyramid* pyramid_create(cairo_surface_t* base);
void pyramid_free(PcbPyramid* p);

int pyramid_level_count(const PcbPyramid* p);
cairo_surface_t* pyramid_get_level(const PcbPyramid* p, int level);

int pyramid_pick_level(int level_count, double scale);

#endif
