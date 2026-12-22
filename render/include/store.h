#ifndef PCB_STORE_H
#define PCB_STORE_H

/**
 * @file store.h
 * @brief Persistent tile storage.
 * @ingroup render
 */

#include <cairo.h>

#include "cache.h"

/** @brief Build the persistent file path for a tile. 
 * @param[out] out Buffer that receives the generated path.
 * @param[in] size Number of input elements.
 * @param[in] dir Storage directory path.
 * @param[in] key Tile key; receives the key of the completed tile when used as output.
 * @return None.
 */
void store_tile_path(char* out, int size, const char* dir, TileKey key);

/** @brief Create a directory path if it does not exist. 
 * @param[in] path Input file path.
 * @return Operation status or computed integer value.
 */
int store_make_dir(const char* path);

/** @brief Save a tile to persistent storage. 
 * @param[in] dir Storage directory path.
 * @param[in] key Tile key; receives the key of the completed tile when used as output.
 * @param[in] tile Tile surface to store.
 * @return Operation status or computed integer value.
 */
int store_save(const char* dir, TileKey key, cairo_surface_t* tile);

/** @brief Load a tile from persistent storage. 
 * @param[in] dir Storage directory path.
 * @param[in] key Tile key; receives the key of the completed tile when used as output.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
cairo_surface_t* store_load(const char* dir, TileKey key);

/** @brief Delete persistent tiles belonging to an owner. 
 * @param[in] dir Storage directory path.
 * @param[in] owner Owner identifier used to group or remove tiles.
 * @return None.
 */
void store_remove_owner(const char* dir, int owner);

#endif
