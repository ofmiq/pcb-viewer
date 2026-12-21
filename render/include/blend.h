#ifndef PCB_BLEND_H
#define PCB_BLEND_H
#include <cairo.h>

void blend_detail(cairo_surface_t *detail, cairo_surface_t *overview,
                  const cairo_matrix_t *matrix, const double quad[8]);
#endif
