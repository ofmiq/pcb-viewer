#include "pcb/cache.h"

#include <stdlib.h>

typedef struct {
  TileKey key;
  cairo_surface_t* surface;
  long bytes;
  long last_used;
} Entry;

struct TileCache {
  Entry* entries;
  int count;
  int capacity;
  long bytes;
  long max_bytes;
  long tick;
};

TileCache* cache_create(long max_bytes) {
  TileCache* c = calloc(1, sizeof(TileCache));
  if (c != NULL) c->max_bytes = max_bytes;
  return c;
}

void cache_free(TileCache* c) {
  if (c == NULL) return;
  for (int i = 0; i < c->count; i++) {
    cairo_surface_destroy(c->entries[i].surface);
  }
  free(c->entries);
  free(c);
}

static int find(const TileCache* c, TileKey key) {
  for (int i = 0; i < c->count; i++) {
    TileKey k = c->entries[i].key;
    if (k.owner == key.owner && k.level == key.level && k.tx == key.tx && k.ty == key.ty) {
      return i;
    }
  }
  return -1;
}

static void remove_entry(TileCache* c, int i) {
  cairo_surface_destroy(c->entries[i].surface);
  c->bytes -= c->entries[i].bytes;
  c->entries[i] = c->entries[c->count - 1];
  c->count--;
}

cairo_surface_t* cache_get(TileCache* c, TileKey key) {
  int i = find(c, key);
  if (i < 0) return NULL;
  c->entries[i].last_used = ++c->tick;
  return c->entries[i].surface;
}

void cache_put(TileCache* c, TileKey key, cairo_surface_t* surface) {
  int i = find(c, key);
  if (i >= 0) remove_entry(c, i);

  if (c->count == c->capacity) {
    int bigger = c->capacity == 0 ? 64 : c->capacity * 2;
    Entry* entries = realloc(c->entries, bigger * sizeof(Entry));
    if (entries == NULL) {
      cairo_surface_destroy(surface);
      return;
    }
    c->entries = entries;
    c->capacity = bigger;
  }

  Entry* e = &c->entries[c->count++];
  e->key = key;
  e->surface = surface;
  e->bytes = (long)cairo_image_surface_get_stride(surface) * cairo_image_surface_get_height(surface);
  e->last_used = ++c->tick;
  c->bytes += e->bytes;

  while (c->bytes > c->max_bytes && c->count > 1) {
    int oldest = 0;
    for (int j = 1; j < c->count; j++) {
      if (c->entries[j].last_used < c->entries[oldest].last_used) oldest = j;
    }
    remove_entry(c, oldest);
  }
}

void cache_remove_owner(TileCache* c, int owner) {
  for (int i = c->count - 1; i >= 0; i--) {
    if (c->entries[i].key.owner == owner) remove_entry(c, i);
  }
}

long cache_bytes(const TileCache* c) {
  return c->bytes;
}
