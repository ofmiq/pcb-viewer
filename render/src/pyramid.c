#include "pcb/pyramid.h"

#include <stdlib.h>

#define MAX_LEVELS 16
#define MIN_SIZE 256  // no smaller levels once the picture fits in this

struct PcbPyramid {
  cairo_surface_t* levels[MAX_LEVELS];
  int count;
};

// every new pixel is the average of 2x2 old pixels
static cairo_surface_t* half_size(cairo_surface_t* src) {
  int w = cairo_image_surface_get_width(src) / 2;
  int h = cairo_image_surface_get_height(src) / 2;
  if (w < 1 || h < 1) return NULL;

  cairo_surface_t* dst = cairo_image_surface_create(CAIRO_FORMAT_RGB24, w, h);
  if (cairo_surface_status(dst) != CAIRO_STATUS_SUCCESS) {
    cairo_surface_destroy(dst);
    return NULL;
  }

  cairo_surface_flush(src);
  unsigned char* src_data = cairo_image_surface_get_data(src);
  int src_stride = cairo_image_surface_get_stride(src);
  unsigned char* dst_data = cairo_image_surface_get_data(dst);
  int dst_stride = cairo_image_surface_get_stride(dst);

  for (int y = 0; y < h; y++) {
    unsigned int* out = (unsigned int*)(dst_data + y * dst_stride);
    unsigned int* top = (unsigned int*)(src_data + 2 * y * src_stride);
    unsigned int* bottom = (unsigned int*)(src_data + (2 * y + 1) * src_stride);

    for (int x = 0; x < w; x++) {
      unsigned int p[4] = {top[2 * x], top[2 * x + 1], bottom[2 * x], bottom[2 * x + 1]};
      unsigned int r = 0, g = 0, b = 0;
      for (int i = 0; i < 4; i++) {
        r += (p[i] >> 16) & 255;
        g += (p[i] >> 8) & 255;
        b += p[i] & 255;
      }
      out[x] = ((r / 4) << 16) | ((g / 4) << 8) | (b / 4);
    }
  }

  cairo_surface_mark_dirty(dst);
  return dst;
}

PcbPyramid* pyramid_create(cairo_surface_t* base) {
  if (base == NULL) return NULL;

  PcbPyramid* p = calloc(1, sizeof(PcbPyramid));
  if (p == NULL) {
    cairo_surface_destroy(base);
    return NULL;
  }
  p->levels[0] = base;
  p->count = 1;

  while (p->count < MAX_LEVELS) {
    cairo_surface_t* last = p->levels[p->count - 1];
    if (cairo_image_surface_get_width(last) <= MIN_SIZE &&
        cairo_image_surface_get_height(last) <= MIN_SIZE) {
      break;
    }
    cairo_surface_t* next = half_size(last);
    if (next == NULL) break;
    p->levels[p->count++] = next;
  }
  return p;
}

void pyramid_free(PcbPyramid* p) {
  if (p == NULL) return;
  for (int i = 0; i < p->count; i++) {
    cairo_surface_destroy(p->levels[i]);
  }
  free(p);
}

int pyramid_level_count(const PcbPyramid* p) {
  return p->count;
}

cairo_surface_t* pyramid_get_level(const PcbPyramid* p, int level) {
  if (level < 0 || level >= p->count) return NULL;
  return p->levels[level];
}

int pyramid_pick_level(const PcbPyramid* p, double scale) {
  int level = 0;
  // level + 1 pixel is (2 << level) original pixels, use it while it is not bigger than 1 screen pixel
  while (level + 1 < p->count && scale * (2 << level) <= 1) {
    level++;
  }
  return level;
}
