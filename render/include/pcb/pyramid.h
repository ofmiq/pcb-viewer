#ifndef PCB_PYRAMID_H
#define PCB_PYRAMID_H

#include <cairo.h>

typedef struct PcbPyramid PcbPyramid;

PcbPyramid* pyramid_create(cairo_surface_t* base);
void pyramid_free(PcbPyramid* p);

int pyramid_level_count(const PcbPyramid* p);
cairo_surface_t* pyramid_get_level(const PcbPyramid* p, int level);

int pyramid_pick_level(const PcbPyramid* p, double scale);

#endif  
