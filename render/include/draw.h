#ifndef DRAW_H
#define DRAW_H

#include <cairo.h>

#include "camera.h"

void draw_image(cairo_t* cr, cairo_surface_t* img, const Camera* cam);

#endif
