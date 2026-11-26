#include <stdio.h>

#include "image.h"
#include "pcb/scene.h"

#define TMP_FILE "test_scene_tmp.png"
#define TMP_OVER "test_scene_over.png"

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

static void test_layers(void) {
  // black 4x4 overview, layer 2x2: red, green / blue, white
  unsigned char black[4 * 4 * 3] = {0};
  PcbImage over = {4, 4, 3, 12, black};
  unsigned char colors[] = {255, 0, 0, 0, 255, 0, 0, 0, 255, 255, 255, 255};
  PcbImage photo = {2, 2, 3, 6, colors};
  image_save_png(&over, TMP_OVER);
  image_save_png(&photo, TMP_FILE);

  PcbScene* scene = scene_create();
  scene_set_overview(scene, TMP_OVER);

  double bad[9] = {0, 0, 0, 0, 0, 0, 0, 0, 1};
  double shift[9] = {1, 0, 1, 0, 1, 1, 0, 0, 1};  // move by (1, 1)
  double big[9] = {2, 0, 0, 0, 2, 0, 0, 0, 1};    // scale 2
  check("bad matrix", scene_add_layer(scene, TMP_FILE, bad) == -1, 1);
  check("bad path", scene_add_layer(scene, "no_such_file.png", shift) == -1, 1);
  check("first id", scene_add_layer(scene, TMP_FILE, shift), 0);

  PcbView v = {10, 0, 0};
  cairo_surface_t* out = cairo_image_surface_create(CAIRO_FORMAT_RGB24, 100, 100);
  cairo_t* cr = cairo_create(out);
  scene_draw(scene, &v, cr, 100, 100);
  check("overview black", pixel(out, 5, 5), 0x000000);
  check("shifted red", pixel(out, 15, 15), 0xff0000);
  check("shifted green", pixel(out, 25, 15), 0x00ff00);
  check("shifted white", pixel(out, 25, 25), 0xffffff);
  check("overview next to layer", pixel(out, 35, 15), 0x000000);

  // second layer on top, each photo pixel covers 2x2 world pixels
  check("second id", scene_add_layer(scene, TMP_FILE, big), 1);
  scene_draw(scene, &v, cr, 100, 100);
  check("scaled red", pixel(out, 15, 15), 0xff0000);
  check("scaled green", pixel(out, 25, 5), 0x00ff00);
  check("scaled blue", pixel(out, 5, 25), 0x0000ff);
  check("scaled white", pixel(out, 35, 35), 0xffffff);

  cairo_destroy(cr);
  cairo_surface_destroy(out);
  scene_free(scene);
  remove(TMP_OVER);
  remove(TMP_FILE);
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

  test_layers();

  if (failures) printf("%d FAILED\n", failures);
  else printf("all tests passed\n");
  return failures != 0;
}
