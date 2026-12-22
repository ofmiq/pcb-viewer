#ifndef PCB_PICTURE_H
#define PCB_PICTURE_H

/**
 * @file picture.h
 * @brief Image pyramid and tile access for a scene picture.
 * @ingroup render
 */

#include <cairo.h>

#include "cache.h"
#include "pyramid.h"
#include "render_config.h"

/** @brief Image pyramid and tile-storage metadata for one scene image. */
typedef struct {
  int owner;
  const char* dir;
  PcbPyramid* pyramid;
  int count;
  int widths[MAX_LEVELS];
  int heights[MAX_LEVELS];
} Picture;

/** @brief Create a picture and its image pyramid from a Cairo surface. 
 * @param[in] base Base image surface.
 * @param[in] owner Owner identifier used to group or remove tiles.
 * @param[in] dir Storage directory path.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
Picture* picture_create(cairo_surface_t* base, int owner, const char* dir);

/** @brief Release a picture and its pyramid. 
 * @param[in,out] p Picture to load or process.
 * @return None.
 */
void picture_free(Picture* p);

/** @brief Enable persistent tile storage for a picture. 
 * @param[in,out] p Picture to load or process.
 * @param[in] dir Storage directory path.
 * @return None.
 */
void picture_enable_disk(Picture* p, const char* dir);

/** @brief Return the picture owner identifier. 
 * @param[in] p Picture to load or process.
 * @return Operation status or computed integer value.
 */
int picture_owner(const Picture* p);

/** @brief Return the number of available pyramid levels. 
 * @param[in] p Picture to load or process.
 * @return Operation status or computed integer value.
 */
int picture_level_count(const Picture* p);

/** @brief Return the width of a pyramid level. 
 * @param[in] p Picture to load or process.
 * @param[in] level Pyramid level index.
 * @return Operation status or computed integer value.
 */
int picture_level_width(const Picture* p, int level);

/** @brief Return the height of a pyramid level. 
 * @param[in] p Picture to load or process.
 * @param[in] level Pyramid level index.
 * @return Operation status or computed integer value.
 */
int picture_level_height(const Picture* p, int level);

/** @brief Get the image-space bounds of a tile. 
 * @param[in] p Picture to load or process.
 * @param[in] level Pyramid level index.
 * @param[in] tx Tile column index.
 * @param[in] ty Tile row index.
 * @param[out] x0 Left coordinate of the rectangle.
 * @param[out] y0 Top coordinate of the rectangle.
 * @param[out] x1 Right coordinate of the rectangle.
 * @param[out] y1 Bottom coordinate of the rectangle.
 * @return None.
 */
void picture_tile_bounds(const Picture* p, int level, int tx, int ty, int* x0, int* y0, int* x1,
                         int* y1);

/** @brief Get a tile from the picture pyramid. 
 * @param[in] p Picture to load or process.
 * @param[in] key Tile key; receives the key of the completed tile when used as output.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
cairo_surface_t* picture_get_tile(const Picture* p, TileKey key);

#endif
