/**
 * @file image_surface.c
 * @brief Tiled image rendering and scene management implementation.
 * @ingroup render
 */

#include "image_surface.h"

#include <stddef.h>

cairo_surface_t* pcb_image_to_cairo_surface(const PcbImage* img) {
  if (img == NULL || img->data == NULL) {
    return NULL;
  }
  if (img->width <= 0 || img->height <= 0) {
    return NULL;
  }
  if (img->channels != 1 && img->channels != 3 && img->channels != 4) {
    return NULL;
  }

  cairo_surface_t* surface =
      cairo_image_surface_create(CAIRO_FORMAT_RGB24, img->width, img->height);
  if (cairo_surface_status(surface) != CAIRO_STATUS_SUCCESS) {
    cairo_surface_destroy(surface);
    return NULL;
  }

  unsigned char* data = cairo_image_surface_get_data(surface);
  int stride = cairo_image_surface_get_stride(surface);

  for (int y = 0; y < img->height; ++y) {
    unsigned int* dst = (unsigned int*)(data + y * stride);
    unsigned char* src = img->data + y * img->width * img->channels;

    for (int x = 0; x < img->width; ++x) {
      unsigned int r, g, b;
      if (img->channels == 1) {
        r = g = b = src[x];
      } else {
        r = src[x * img->channels];
        g = src[x * img->channels + 1];
        b = src[x * img->channels + 2];
      }
      dst[x] = (r << 16) | (g << 8) | b;
    }
  }

  cairo_surface_mark_dirty(surface);
  return surface;
}
