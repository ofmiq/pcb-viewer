#include <stdint.h>
#include <stdio.h>

#include "image_surface.h"

static int failures = 0;

static void check(const char* name, unsigned got, unsigned expected) {
  int ok = got == expected;
  if (!ok) {
    failures++;
  }
  printf("%s %s: got %06x, expected %06x\n", ok ? "OK  " : "FAIL", name, got, expected);
}

static unsigned pixel(cairo_surface_t* s, int x, int y) {
  uint8_t* data = cairo_image_surface_get_data(s);
  int stride = cairo_image_surface_get_stride(s);
  return *(uint32_t*)(data + y * stride + x * 4) & 0xffffff;
}

static void test_rgb(void) {
  uint8_t data[] = {255, 0, 0, 0, 255, 0, 0, 0, 255, 10, 20, 30};
  PcbImage img = {2, 2, 3, 6, data};
  cairo_surface_t* s = pcb_image_to_cairo_surface(&img);
  check("rgb surface", s != NULL, 1);
  if (!s) {
    return;
  }
  check("rgb size", cairo_image_surface_get_width(s) * 10 + cairo_image_surface_get_height(s), 22);
  check("rgb red", pixel(s, 0, 0), 0xff0000);
  check("rgb green", pixel(s, 1, 0), 0x00ff00);
  check("rgb blue", pixel(s, 0, 1), 0x0000ff);
  check("rgb mixed", pixel(s, 1, 1), 0x0a141e);
  cairo_surface_destroy(s);
}

static void test_gray(void) {
  uint8_t data[] = {0, 128, 255};
  PcbImage img = {3, 1, 1, 3, data};
  cairo_surface_t* s = pcb_image_to_cairo_surface(&img);
  check("gray surface", s != NULL, 1);
  if (!s) {
    return;
  }
  check("gray 0", pixel(s, 0, 0), 0x000000);
  check("gray 128", pixel(s, 1, 0), 0x808080);
  check("gray 255", pixel(s, 2, 0), 0xffffff);
  cairo_surface_destroy(s);
}

static void test_rgba(void) {
  uint8_t data[] = {1, 2, 3, 0};
  PcbImage img = {1, 1, 4, 4, data};
  cairo_surface_t* s = pcb_image_to_cairo_surface(&img);
  check("rgba surface", s != NULL, 1);
  if (!s) {
    return;
  }
  check("rgba color", pixel(s, 0, 0), 0x010203);
  cairo_surface_destroy(s);
}

static void test_invalid(void) {
  uint8_t data[8] = {0};
  PcbImage two = {1, 1, 2, 2, data};
  PcbImage empty = {0, 1, 3, 0, data};
  PcbImage nodata = {1, 1, 3, 3, NULL};
  check("null image", pcb_image_to_cairo_surface(NULL) == NULL, 1);
  check("2 channels", pcb_image_to_cairo_surface(&two) == NULL, 1);
  check("zero width", pcb_image_to_cairo_surface(&empty) == NULL, 1);
  check("no data", pcb_image_to_cairo_surface(&nodata) == NULL, 1);
}

int main(void) {
  test_rgb();
  test_gray();
  test_rgba();
  test_invalid();
  if (failures) {
    printf("%d FAILED\n", failures);
  } else {
    printf("all tests passed\n");
  }
  return failures != 0;
}
