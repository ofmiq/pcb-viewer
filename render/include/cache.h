#ifndef PCB_CACHE_H
#define PCB_CACHE_H

/**
 * @file cache.h
 * @brief In-memory tile cache with usage tracking.
 * @ingroup render
 */

#include <cairo.h>

/** @brief Unique address of a tile within an image owner and pyramid level. */
typedef struct {
  int owner, level, tx, ty;
} TileKey;

/** @brief Tile cache entry and its memory/usage metadata. */
typedef struct {
  TileKey key;
  cairo_surface_t* surface;
  long bytes;
  long last_used;
} Entry;

/** @brief In-memory tile cache with a bounded capacity. */
typedef struct {
  Entry* entries;
  int count;
  int capacity;
  long bytes;
  long max_bytes;
  long tick;
} TileCache;

/** @brief Create a tile cache with the specified memory limit. 
 * @param[in] max_bytes Maximum cache size in bytes.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
TileCache* cache_create(long max_bytes);

/** @brief Release all entries and destroy the tile cache. 
 * @param[in] c Tile cache object.
 * @return None.
 */
void cache_free(TileCache* c);

/** @brief Retrieve a cached tile and update its usage information. 
 * @param[in] c Tile cache object.
 * @param[in] key Tile key; receives the key of the completed tile when used as output.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
cairo_surface_t* cache_get(TileCache* c, TileKey key);

/** @brief Insert or replace a tile in the cache. 
 * @param[in] c Tile cache object.
 * @param[in] key Tile key; receives the key of the completed tile when used as output.
 * @param[in] surface Cairo image surface.
 * @return None.
 */
void cache_put(TileCache* c, TileKey key, cairo_surface_t* surface);

/** @brief Remove all cached tiles belonging to an owner. 
 * @param[in] c Tile cache object.
 * @param[in] owner Owner identifier used to group or remove tiles.
 * @return None.
 */
void cache_remove_owner(TileCache* c, int owner);

/** @brief Return the current cache memory usage in bytes. 
 * @param[in] c Tile cache object.
 * @return Current byte count.
 */
long cache_bytes(const TileCache* c);

#endif
