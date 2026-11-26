#include <stdio.h>

#include "image.h"
#include "pcb/scene.h"

#define TMP_FILE "test_scene_tmp.png"

static int failures = 0;

static void check(const char* name, unsigned got, unsigned expected) {
  int ok = got == expected;
  if (!ok) failures++;
  printf("%s %s: got %06x, expected %06x\n", ok ? "OK  " : "FAIL", name, got, expected);
}

static unsigned pixel(cairo_surface_t* s, int x, int y) {
  unsigned char* data = cairo_image_surface_get_data(s);
  int stride = cairo_image_surface_get_stride(s);
  unsigned int* row = (unsigned int*)(data + y * stride);
  return row[x] & 0xffffff;
}

int main(void) {
  // 2x2 overview: red, green / blue, white
  unsigned char data[] = {255, 0, 0, 0, 255, 0, 0, 0, 255, 255, 255, 255};
  PcbImage img = {2, 2, 3, 6, data};
  image_save_png(&img, TMP_FILE);

  PcbScene* scene = scene_create();
  double w, h;
  scene_get_world_size(scene, &w, &h);
  check("empty world", (int)(w + h), 0);
  check("bad path", scene_set_overview(scene, "no_such_file.png") != 0, 1);

  check("load", scene_set_overview(scene, TMP_FILE), 0);
  scene_get_world_size(scene, &w, &h);
  check("world size", (int)(w * 10 + h), 22);

  // world pixel (0,0) lands on screen x 10..20, y 20..30
  PcbView v = {10, 10, 20};
  cairo_surface_t* out = cairo_image_surface_create(CAIRO_FORMAT_RGB24, 100, 100);
  cairo_t* cr = cairo_create(out);
  scene_draw(scene, &v, cr, 100, 100);
  cairo_destroy(cr);

  check("background", pixel(out, 5, 5), 0x262626);
  check("red", pixel(out, 15, 25), 0xff0000);
  check("green", pixel(out, 25, 25), 0x00ff00);
  check("blue", pixel(out, 15, 35), 0x0000ff);
  check("white", pixel(out, 25, 35), 0xffffff);
  check("after world", pixel(out, 35, 25), 0x262626);

  cairo_surface_destroy(out);
  scene_free(scene);
  remove(TMP_FILE);

  if (failures) printf("%d FAILED\n", failures);
  else printf("all tests passed\n");
  return failures != 0;
}
