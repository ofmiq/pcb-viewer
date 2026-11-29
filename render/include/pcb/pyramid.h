#ifndef PCB_PYRAMID_H
#define PCB_PYRAMID_H

#include <cairo.h>

/* Copies of one picture, each level is 2 times smaller than the previous one.
   Level 0 is the original. */
typedef struct PcbPyramid PcbPyramid;

/* Takes the surface (level 0) and builds the smaller levels.
   The pyramid owns the surface, it is destroyed even if NULL is returned. */
PcbPyramid* pyramid_create(cairo_surface_t* base);
void pyramid_free(PcbPyramid* p);

int pyramid_level_count(const PcbPyramid* p);
cairo_surface_t* pyramid_get_level(const PcbPyramid* p, int level);

/* scale = screen pixels per original pixel.
   Gives the smallest picture that is still not smaller than the screen size. */
int pyramid_pick_level(const PcbPyramid* p, double scale);

#endif  // PCB_PYRAMID_H
