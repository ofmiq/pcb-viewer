#ifndef PCB_PICTURE_H
#define PCB_PICTURE_H

#include <cairo.h>

#include "pcb/cache.h"

typedef struct Picture Picture;

Picture* picture_create(cairo_surface_t* base, int owner, const char* dir);
void picture_free(Picture* p);

int picture_owner(const Picture* p);
int picture_level_count(const Picture* p);
int picture_level_width(const Picture* p, int level);
int picture_level_height(const Picture* p, int level);

void picture_tile_bounds(const Picture* p, int level, int tx, int ty, int* x0, int* y0, int* x1,
                         int* y1);

cairo_surface_t* picture_get_tile(const Picture* p, TileKey key);

#endif
