#ifndef PCB_PYRAMID_H
#define PCB_PYRAMID_H

/**
 * @file pyramid.h
 * @brief Cairo image pyramid construction and level selection.
 * @ingroup render
 */

#include <cairo.h>

#include "render_config.h"

/** @brief Cairo surfaces representing successive image resolutions. */
typedef struct {
  cairo_surface_t* levels[MAX_LEVELS];
  int count;
} PcbPyramid;

/** @brief Build a Cairo image pyramid from a base surface. 
 * @param[in] base Base image surface.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
PcbPyramid* pyramid_create(cairo_surface_t* base);

/** @brief Release all levels in an image pyramid. 
 * @param[in,out] p Picture to load or process.
 * @return None.
 */
void pyramid_free(PcbPyramid* p);

/** @brief Return the number of pyramid levels. 
 * @param[in] p Picture to load or process.
 * @return Operation status or computed integer value.
 */
int pyramid_level_count(const PcbPyramid* p);

/** @brief Get a surface at the requested pyramid level. 
 * @param[in] p Picture to load or process.
 * @param[in] level Pyramid level index.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
cairo_surface_t* pyramid_get_level(const PcbPyramid* p, int level);

/** @brief Select a pyramid level suitable for the current scale. 
 * @param[in] level_count Number of pyramid levels.
 * @param[in] scale Current view scale.
 * @return Operation status or computed integer value.
 */
int pyramid_pick_level(int level_count, double scale);

#endif
