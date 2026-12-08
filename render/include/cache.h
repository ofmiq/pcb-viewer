#ifndef PCB_CACHE_H
#define PCB_CACHE_H

#include <cairo.h>

typedef struct {
  int owner, level, tx, ty;
} TileKey;

typedef struct {
  TileKey key;
  cairo_surface_t* surface;
  long bytes;
  long last_used;
} Entry;

typedef struct {
  Entry* entries;
  int count;
  int capacity;
  long bytes;
  long max_bytes;
  long tick;
} TileCache;

TileCache* cache_create(long max_bytes);
void cache_free(TileCache* c);

cairo_surface_t* cache_get(TileCache* c, TileKey key);

void cache_put(TileCache* c, TileKey key, cairo_surface_t* surface);

void cache_remove_owner(TileCache* c, int owner);

long cache_bytes(const TileCache* c);

#endif
