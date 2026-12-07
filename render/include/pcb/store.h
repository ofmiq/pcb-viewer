#ifndef PCB_STORE_H
#define PCB_STORE_H

#include <cairo.h>

#include "pcb/cache.h"

void store_tile_path(char* out, int size, const char* dir, TileKey key);

int store_make_dir(const char* path);

int store_save(const char* dir, TileKey key, cairo_surface_t* tile);

cairo_surface_t* store_load(const char* dir, TileKey key);

void store_remove_owner(const char* dir, int owner);

#endif
