#ifndef PCB_WARP_H
#define PCB_WARP_H

/**
 * @file warp.h
 * @brief Projective geometry and Cairo surface warping.
 * @ingroup render
 */

#include <cairo.h>

/** @brief Check whether a homography represents an affine transform. 
 * @param[in] H Receives the height in world coordinates.
 * @return Operation status or computed integer value.
 */
int warp_is_affine(const double H[9]);

/** @brief Project a point through a homography. 
 * @param[in] H Receives the height in world coordinates.
 * @param[in] x X coordinate.
 * @param[in] y Y coordinate.
 * @param[out] wx Receives the world-space X coordinate.
 * @param[out] wy Receives the world-space Y coordinate.
 * @return Operation status or computed integer value.
 */
int warp_project(const double H[9], double x, double y, double* wx, double* wy);

/** @brief Project the four image corners through a homography. 
 * @param[in] H Receives the height in world coordinates.
 * @param[in] width Receives or specifies the image width in pixels.
 * @param[in] height Receives or specifies the image height in pixels.
 * @param[out] quad Receives or contains the projected quadrilateral.
 * @return Operation status or computed integer value.
 */
int warp_quad(const double H[9], int width, int height, double quad[8]);

/** @brief Warp a Cairo surface and calculate its placement. 
 * @param[in] src Source image or input point array.
 * @param[in] H Receives the height in world coordinates.
 * @param[out] quad Receives or contains the projected quadrilateral.
 * @param[out] placement Receives the surface placement transform.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
cairo_surface_t* warp_surface(cairo_surface_t* src, const double H[9], const double quad[8],
                              cairo_matrix_t* placement);

#endif
