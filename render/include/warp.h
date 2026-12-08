#ifndef PCB_WARP_H
#define PCB_WARP_H

#include <cairo.h>

int warp_is_affine(const double H[9]);

int warp_project(const double H[9], double x, double y, double* wx, double* wy);

int warp_quad(const double H[9], int width, int height, double quad[8]);

cairo_surface_t* warp_surface(cairo_surface_t* src, const double H[9], const double quad[8],
                              cairo_matrix_t* placement);

#endif
