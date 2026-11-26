#ifndef PCB_IMAGE_SURFACE_H
#define PCB_IMAGE_SURFACE_H

#include <cairo.h>

#include "image.h"


cairo_surface_t* pcb_image_to_cairo_surface(const PcbImage* img);

#endif 
