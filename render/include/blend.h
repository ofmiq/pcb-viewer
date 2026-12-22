#ifndef PCB_BLEND_H
#define PCB_BLEND_H

/**
 * @file blend.h
 * @brief Blending of detail imagery over the overview.
 * @ingroup render
 */
#include <cairo.h>

/** @brief Blend a detail image into its overview region.
 * @param[in] detail Detail image or surface.
 * @param[in] overview Reference overview image or object.
 * @param[in] matrix Transformation matrix.
 * @param[out] quad Receives or contains the projected quadrilateral.
 * @return None.
 */
void blend_detail(cairo_surface_t* detail, cairo_surface_t* overview, const cairo_matrix_t* matrix,
                  const double quad[8]);
#endif
