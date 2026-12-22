#ifndef PCB_IMAGE_SURFACE_H
#define PCB_IMAGE_SURFACE_H

/**
 * @file image_surface.h
 * @brief Conversion from core images to Cairo surfaces.
 * @ingroup render
 */

#include <cairo.h>

#include "image.h"

/** @brief Convert a core image into a Cairo image surface. 
 * @param[in] img Source image.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
cairo_surface_t* pcb_image_to_cairo_surface(const PcbImage* img);

#endif
