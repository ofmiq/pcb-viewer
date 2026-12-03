#ifndef PCB_WARP_H
#define PCB_WARP_H

#include <cairo.h>

/* H is a 3x3 matrix in row-major order, normalized so that H[8] == 1.
 * It maps photo pixels to world pixels. */

int warp_is_affine(const double H[9]);

/* Projects the point (x, y) through H. Returns 0 when the point goes behind the horizon. */
int warp_project(const double H[9], double x, double y, double* wx, double* wy);

/* Projects the four corners of a width x height photo into quad (x0 y0 ... x3 y3, clockwise
 * from the top left). Returns 0 when the result is not a convex quad. */
int warp_quad(const double H[9], int width, int height, double quad[8]);

/* Redraws the photo as it looks in the world, so cairo can draw it with a plain translate
 * and scale. placement maps the result pixels to the world. The pixels outside the photo
 * are black, so the caller should clip with the quad. Does not free src. */
cairo_surface_t* warp_surface(cairo_surface_t* src, const double H[9], const double quad[8],
                              cairo_matrix_t* placement);

#endif
