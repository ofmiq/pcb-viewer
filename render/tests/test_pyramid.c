#include <math.h>
#include <stdio.h>

#include "pyramid.h"

static int failures = 0;

static void check(const char* name, double got, double expected) {
  int ok = fabs(got - expected) < 1e-9;
  if (!ok) {
    failures++;
  }
  printf("%s %s: got %f, expected %f\n", ok ? "OK  " : "FAIL", name, got, expected);
}

static cairo_surface_t* make_surface(int w, int h) {
  cairo_surface_t* s = cairo_image_surface_create(CAIRO_FORMAT_RGB24, w, h);
  unsigned char* data = cairo_image_surface_get_data(s);
  int stride = cairo_image_surface_get_stride(s);
  for (int y = 0; y < h; ++y) {
    unsigned int* row = (unsigned int*)(data + y * stride);
    for (int x = 0; x < w; ++x) {
      unsigned int g = (x % 2) * 100 + (y % 2) * 50;
      row[x] = (g << 16) | (g << 8) | g;
    }
  }
  cairo_surface_mark_dirty(s);
  return s;
}

static unsigned int pixel(cairo_surface_t* s, int x, int y) {
  unsigned char* data = cairo_image_surface_get_data(s);
  int stride = cairo_image_surface_get_stride(s);
  return ((unsigned int*)(data + y * stride))[x] & 0xffffff;
}

int main(void) {
  PcbPyramid* small = pyramid_create(make_surface(100, 50));
  check("small has one level", pyramid_level_count(small), 1);
  check("no level 1", pyramid_get_level(small, 1) == NULL, 1);
  pyramid_free(small);

  PcbPyramid* p = pyramid_create(make_surface(2000, 1000));
  check("levels", pyramid_level_count(p), 4);
  cairo_surface_t* last = pyramid_get_level(p, 3);
  check("last width", cairo_image_surface_get_width(last), 250);
  check("last height", cairo_image_surface_get_height(last), 125);

  check("level 1 pixel", pixel(pyramid_get_level(p, 1), 10, 7), 0x4b4b4b);
  check("level 3 pixel", pixel(last, 100, 100), 0x4b4b4b);

  check("pick scale 5", pyramid_pick_level(pyramid_level_count(p), 5), 0);
  check("pick scale 1", pyramid_pick_level(pyramid_level_count(p), 1), 0);
  check("pick scale 0.6", pyramid_pick_level(pyramid_level_count(p), 0.6), 0);
  check("pick scale 0.5", pyramid_pick_level(pyramid_level_count(p), 0.5), 1);
  check("pick scale 0.3", pyramid_pick_level(pyramid_level_count(p), 0.3), 1);
  check("pick scale 0.25", pyramid_pick_level(pyramid_level_count(p), 0.25), 2);
  check("pick scale 0.001", pyramid_pick_level(pyramid_level_count(p), 0.001), 3);
  pyramid_free(p);

  check("null base", pyramid_create(NULL) == NULL, 1);

  if (failures) {
    printf("%d FAILED\n", failures);
  } else {
    printf("all tests passed\n");
  }
  return failures != 0;
}
