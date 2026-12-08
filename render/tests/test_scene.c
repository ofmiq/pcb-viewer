#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>

#include "image.h"
#include "scene.h"
#include "store.h"

#define DISK_DIR "test_scene_cache"
#define TMP_FILE "test_scene_tmp.png"
#define TMP_OVER "test_scene_over.png"
#define TMP_BLUE "test_scene_blue.png"

static int failures = 0;

static void check(const char* name, unsigned got, unsigned expected) {
  int ok = got == expected;
  if (!ok) {
    failures++;
  }
  printf("%s %s: got %06x, expected %06x\n", ok ? "OK  " : "FAIL", name, got, expected);
}

static unsigned pixel(cairo_surface_t* s, int x, int y) {
  unsigned char* data = cairo_image_surface_get_data(s);
  int stride = cairo_image_surface_get_stride(s);
  unsigned int* row = (unsigned int*)(data + y * stride);
  return row[x] & 0xffffff;
}

static void test_layers(void) {
  unsigned char black[4 * 4 * 3] = {0};
  PcbImage over = {4, 4, 3, 12, black};
  unsigned char colors[] = {255, 0, 0, 0, 255, 0, 0, 0, 255, 255, 255, 255};
  PcbImage photo = {2, 2, 3, 6, colors};
  image_save_png(&over, TMP_OVER);
  image_save_png(&photo, TMP_FILE);

  PcbScene* scene = scene_create(NULL);
  scene_set_overview(scene, TMP_OVER);

  double bad[9] = {0, 0, 0, 0, 0, 0, 0, 0, 1};
  double shift[9] = {1, 0, 1, 0, 1, 1, 0, 0, 1};
  double big[9] = {2, 0, 0, 0, 2, 0, 0, 0, 1};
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

  PcbView cut = {10, -15, 0};
  scene_draw(scene, &cut, cr, 100, 100);
  check("partly visible layer", pixel(out, 10, 15), 0x00ff00);

  check("second id", scene_add_layer(scene, TMP_FILE, big), 1);
  scene_draw(scene, &v, cr, 100, 100);
  check("scaled red", pixel(out, 15, 15), 0xff0000);
  check("scaled green", pixel(out, 25, 5), 0x00ff00);
  check("scaled blue", pixel(out, 5, 25), 0x0000ff);
  check("scaled white", pixel(out, 35, 35), 0xffffff);

  scene_set_layer_selected(scene, 0, 1);
  scene_draw(scene, &v, cr, 100, 100);
  check("selected frame", pixel(out, 10, 15), 0xffcc00);
  scene_set_layer_selected(scene, 0, 0);
  scene_draw(scene, &v, cr, 100, 100);
  check("not selected", pixel(out, 10, 15), 0xff0000);

  cairo_destroy(cr);
  cairo_surface_destroy(out);
  scene_free(scene);
  remove(TMP_OVER);
  remove(TMP_FILE);
}

static void test_perspective(void) {
  unsigned char black[20 * 20 * 3] = {0};
  PcbImage over = {20, 20, 3, 60, black};
  unsigned char halves[10 * 10 * 3];
  for (int y = 0; y < 10; ++y) {
    for (int x = 0; x < 10; ++x) {
      unsigned char* px = halves + (y * 10 + x) * 3;
      px[0] = x < 5 ? 255 : 0;
      px[1] = 0;
      px[2] = x < 5 ? 0 : 255;
    }
  }
  PcbImage photo = {10, 10, 3, 30, halves};
  image_save_png(&over, TMP_OVER);
  image_save_png(&photo, TMP_FILE);

  PcbScene* scene = scene_create(NULL);
  scene_set_overview(scene, TMP_OVER);

  double flip[9] = {1, 0, 0, 0, 1, 0, -0.2, 0, 1};
  double zero_w[9] = {1, 0, 0, 0, 1, 0, 0, 0, 0};
  check("behind horizon", scene_add_layer(scene, TMP_FILE, flip) == -1, 1);
  check("zero H8", scene_add_layer(scene, TMP_FILE, zero_w) == -1, 1);

  double persp[9] = {1, 0, 0, 0, 1, 0, 0.05, 0, 1};
  int id = scene_add_layer(scene, TMP_FILE, persp);
  check("perspective id", id, 0);

  PcbView v = {10, 0, 0};
  cairo_surface_t* out = cairo_image_surface_create(CAIRO_FORMAT_RGB24, 200, 200);
  cairo_t* cr = cairo_create(out);
  scene_draw(scene, &v, cr, 200, 200);

  check("persp red", pixel(out, 35, 15), 0xff0000);
  check("persp blue", pixel(out, 45, 15), 0x0000ff);
  check("persp cut corner", pixel(out, 60, 90), 0x000000);
  check("persp outside", pixel(out, 100, 15), 0x000000);

  check("at inside", scene_layer_at(scene, 1, 1), id);
  check("at cut corner", scene_layer_at(scene, 6, 9) == -1, 1);

  scene_set_layer_selected(scene, id, 1);
  scene_draw(scene, &v, cr, 200, 200);
  check("persp frame", pixel(out, 0, 50), 0xffcc00);

  cairo_destroy(cr);
  cairo_surface_destroy(out);
  scene_free(scene);
  remove(TMP_OVER);
  remove(TMP_FILE);
}

static void test_controls(void) {
  unsigned char black[4 * 4 * 3] = {0};
  PcbImage over = {4, 4, 3, 12, black};
  unsigned char colors[] = {255, 0, 0, 0, 255, 0, 0, 0, 255, 255, 255, 255};
  PcbImage photo_a = {2, 2, 3, 6, colors};
  unsigned char blue[2 * 2 * 3] = {0, 0, 255, 0, 0, 255, 0, 0, 255, 0, 0, 255};
  PcbImage photo_b = {2, 2, 3, 6, blue};
  image_save_png(&over, TMP_OVER);
  image_save_png(&photo_a, TMP_FILE);
  image_save_png(&photo_b, TMP_BLUE);

  PcbScene* scene = scene_create(NULL);
  scene_set_overview(scene, TMP_OVER);
  double move1[9] = {1, 0, 1, 0, 1, 1, 0, 0, 1};
  double move2[9] = {1, 0, 2, 0, 1, 2, 0, 0, 1};
  int a = scene_add_layer(scene, TMP_FILE, move1);
  int b = scene_add_layer(scene, TMP_BLUE, move2);

  PcbView v = {10, 0, 0};
  cairo_surface_t* out = cairo_image_surface_create(CAIRO_FORMAT_RGB24, 100, 100);
  cairo_t* cr = cairo_create(out);

  check("at both", scene_layer_at(scene, 2.5, 2.5), b);
  check("at only A", scene_layer_at(scene, 1.5, 1.5), a);
  check("at nothing", scene_layer_at(scene, 0.5, 0.5) == -1, 1);
  scene_draw(scene, &v, cr, 100, 100);
  check("B on top", pixel(out, 25, 25), 0x0000ff);

  scene_set_layer_visible(scene, b, 0);
  check("at hidden B", scene_layer_at(scene, 2.5, 2.5), a);
  scene_draw(scene, &v, cr, 100, 100);
  check("B hidden", pixel(out, 25, 25), 0xffffff);
  scene_set_layer_visible(scene, b, 1);

  scene_set_layer_order(scene, b, 0);
  check("at after order", scene_layer_at(scene, 2.5, 2.5), a);
  scene_draw(scene, &v, cr, 100, 100);
  check("A on top", pixel(out, 25, 25), 0xffffff);
  scene_set_layer_order(scene, b, 5);
  check("order clamped", scene_layer_at(scene, 2.5, 2.5), b);

  scene_set_layer_opacity(scene, b, 0);
  scene_draw(scene, &v, cr, 100, 100);
  check("B transparent", pixel(out, 25, 25), 0xffffff);

  scene_remove_layer(scene, b);
  check("B removed", scene_layer_at(scene, 3.5, 3.5) == -1, 1);
  check("A still there", scene_layer_at(scene, 1.5, 1.5), a);
  check("new id", scene_add_layer(scene, TMP_BLUE, move2), 2);

  cairo_destroy(cr);
  cairo_surface_destroy(out);
  scene_free(scene);
  remove(TMP_OVER);
  remove(TMP_FILE);
  remove(TMP_BLUE);
}

static unsigned char checker[512 * 512 * 3];

static void test_big_overview(void) {
  for (int i = 0; i < 512 * 512; ++i) {
    int x = i % 512;
    int y = i / 512;
    unsigned char color = ((x + y) % 2) * 255;
    checker[i * 3] = checker[i * 3 + 1] = checker[i * 3 + 2] = color;
  }
  PcbImage img = {512, 512, 3, 512 * 3, checker};
  image_save_png(&img, TMP_OVER);

  PcbScene* scene = scene_create(NULL);
  check("big load", scene_set_overview(scene, TMP_OVER), 0);

  PcbView v = {0.25, 0, 0};
  cairo_surface_t* out = cairo_image_surface_create(CAIRO_FORMAT_RGB24, 200, 200);
  cairo_t* cr = cairo_create(out);
  scene_draw(scene, &v, cr, 200, 200);

  unsigned red = (pixel(out, 50, 50) >> 16) & 255;
  check("checker is gray", red >= 120 && red <= 135, 1);
  check("after big world", pixel(out, 150, 150), 0x262626);

  cairo_destroy(cr);
  cairo_surface_destroy(out);
  scene_free(scene);
  remove(TMP_OVER);
}

#include <string.h>

static unsigned char white[1024 * 600 * 3];

static void test_tile_seams(const char* dir) {
  memset(white, 255, sizeof(white));
  PcbImage big = {1024, 600, 3, 1024 * 3, white};
  unsigned char black[4 * 4 * 3] = {0};
  PcbImage small = {4, 4, 3, 12, black};
  image_save_png(&big, TMP_FILE);
  image_save_png(&small, TMP_OVER);

  PcbScene* scene = scene_create(dir);
  scene_set_overview(scene, TMP_OVER);
  double identity[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
  int id = scene_add_layer(scene, TMP_FILE, identity);

  if (dir != NULL) {
    char path[600];
    TileKey last_tile = {id, 0, 1, 1};
    store_tile_path(path, sizeof(path), dir, last_tile);
    check("disk tile of level 0", access(path, F_OK), 0);
    TileKey small_level = {id, 1, 0, 0};
    store_tile_path(path, sizeof(path), dir, small_level);
    check("disk tile of level 1", access(path, F_OK), 0);
  }

  PcbView v = {0.7, 0, 0};
  cairo_surface_t* out = cairo_image_surface_create(CAIRO_FORMAT_RGB24, 800, 500);
  cairo_t* cr = cairo_create(out);
  scene_draw(scene, &v, cr, 800, 500);
  check("seam left", pixel(out, 357, 100), 0xffffff);
  check("seam on x", pixel(out, 358, 100), 0xffffff);
  check("seam right", pixel(out, 359, 100), 0xffffff);
  check("seam on y", pixel(out, 100, 358), 0xffffff);
  check("seam cross", pixel(out, 358, 358), 0xffffff);

  long with_layer = scene_cache_bytes(scene);
  check("tiles cached", with_layer > 0, 1);
  scene_draw(scene, &v, cr, 800, 500);
  check("same tiles again", scene_cache_bytes(scene), with_layer);

  scene_set_layer_opacity(scene, id, 0.5);
  scene_draw(scene, &v, cr, 800, 500);
  check("alpha seam x", pixel(out, 358, 100), pixel(out, 300, 100));
  check("alpha seam y", pixel(out, 100, 358), pixel(out, 100, 300));

  scene_remove_layer(scene, id);
  check("layer tiles removed", scene_cache_bytes(scene) < with_layer, 1);

  cairo_destroy(cr);
  cairo_surface_destroy(out);
  scene_free(scene);
  remove(TMP_FILE);
  remove(TMP_OVER);
  if (dir != NULL) {
    rmdir(dir);
  }
}

static void test_disk(void) {
  unsigned char black[4 * 4 * 3] = {0};
  PcbImage over = {4, 4, 3, 12, black};
  unsigned char colors[] = {255, 0, 0, 0, 255, 0, 0, 0, 255, 255, 255, 255};
  PcbImage photo = {2, 2, 3, 6, colors};
  image_save_png(&over, TMP_OVER);
  image_save_png(&photo, TMP_FILE);

  PcbScene* scene = scene_create(DISK_DIR);
  scene_set_overview(scene, TMP_OVER);
  double shift[9] = {1, 0, 1, 0, 1, 1, 0, 0, 1};
  int id = scene_add_layer(scene, TMP_FILE, shift);

  PcbView v = {10, 0, 0};
  cairo_surface_t* out = cairo_image_surface_create(CAIRO_FORMAT_RGB24, 100, 100);
  cairo_t* cr = cairo_create(out);
  scene_draw(scene, &v, cr, 100, 100);
  check("disk overview", pixel(out, 5, 5), 0x000000);
  check("disk red", pixel(out, 15, 15), 0xff0000);
  check("disk green", pixel(out, 25, 15), 0x00ff00);
  check("disk white", pixel(out, 25, 25), 0xffffff);

  char layer_file[600];
  char overview_file[600];
  TileKey layer_tile = {id, 0, 0, 0};
  TileKey overview_tile = {-1, 0, 0, 0};
  store_tile_path(layer_file, sizeof(layer_file), DISK_DIR, layer_tile);
  store_tile_path(overview_file, sizeof(overview_file), DISK_DIR, overview_tile);
  check("layer file", access(layer_file, F_OK), 0);
  check("overview file", access(overview_file, F_OK), 0);

  scene_remove_layer(scene, id);
  check("layer file removed", access(layer_file, F_OK), -1);
  check("overview file stays", access(overview_file, F_OK), 0);

  scene_free(scene);
  check("overview file removed", access(overview_file, F_OK), -1);

  cairo_destroy(cr);
  cairo_surface_destroy(out);
  remove(TMP_OVER);
  remove(TMP_FILE);
  rmdir(DISK_DIR);
}

static int notified = 0;
static pthread_mutex_t notified_lock = PTHREAD_MUTEX_INITIALIZER;

static void notify(void* user) {
  (void)user;
  pthread_mutex_lock(&notified_lock);
  notified++;
  pthread_mutex_unlock(&notified_lock);
}

static int notified_count(void) {
  pthread_mutex_lock(&notified_lock);
  int n = notified;
  pthread_mutex_unlock(&notified_lock);
  return n;
}

static int wait_for_notifications(int count) {
  struct timespec t = {0, 1000000L};
  for (int i = 0; i < 5000; ++i) {
    if (notified_count() >= count) {
      return 1;
    }
    nanosleep(&t, NULL);
  }
  return 0;
}

static void test_async(const char* dir) {
  unsigned char black[4 * 4 * 3] = {0};
  PcbImage over = {4, 4, 3, 12, black};
  unsigned char colors[] = {255, 0, 0, 0, 255, 0, 0, 0, 255, 255, 255, 255};
  PcbImage photo = {2, 2, 3, 6, colors};
  image_save_png(&over, TMP_OVER);
  image_save_png(&photo, TMP_FILE);

  PcbScene* scene = scene_create(dir);
  scene_set_redraw_callback(scene, notify, NULL);
  int base = notified_count();
  scene_set_overview(scene, TMP_OVER);
  double shift[9] = {1, 0, 1, 0, 1, 1, 0, 0, 1};
  scene_add_layer(scene, TMP_FILE, shift);

  PcbView v = {10, 0, 0};
  cairo_surface_t* out = cairo_image_surface_create(CAIRO_FORMAT_RGB24, 100, 100);
  cairo_t* cr = cairo_create(out);

  scene_draw(scene, &v, cr, 100, 100);
  check("async first draw is empty", pixel(out, 15, 15), 0x262626);
  check("async tiles arrive", wait_for_notifications(base + 2), 1);

  scene_draw(scene, &v, cr, 100, 100);
  check("async overview", pixel(out, 5, 5), 0x000000);
  check("async red", pixel(out, 15, 15), 0xff0000);
  check("async green", pixel(out, 25, 15), 0x00ff00);
  check("async white", pixel(out, 25, 25), 0xffffff);
  check("async tiles cached", scene_cache_bytes(scene) > 0, 1);

  cairo_destroy(cr);
  cairo_surface_destroy(out);
  scene_free(scene);
  remove(TMP_OVER);
  remove(TMP_FILE);
  if (dir != NULL) {
    rmdir(dir);
  }
}

static void test_async_fallback(const char* dir) {
  memset(white, 255, sizeof(white));
  PcbImage big = {1024, 600, 3, 1024 * 3, white};
  unsigned char black[4 * 4 * 3] = {0};
  PcbImage small = {4, 4, 3, 12, black};
  image_save_png(&big, TMP_FILE);
  image_save_png(&small, TMP_OVER);

  PcbScene* scene = scene_create(dir);
  scene_set_redraw_callback(scene, notify, NULL);
  int base = notified_count();
  scene_set_overview(scene, TMP_OVER);
  double identity[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
  scene_add_layer(scene, TMP_FILE, identity);

  cairo_surface_t* out = cairo_image_surface_create(CAIRO_FORMAT_RGB24, 800, 500);
  cairo_t* cr = cairo_create(out);

  PcbView far = {0.2, 0, 0};
  scene_draw(scene, &far, cr, 800, 500);
  check("fallback far tiles arrive", wait_for_notifications(base + 2), 1);
  scene_draw(scene, &far, cr, 800, 500);
  check("fallback far picture", pixel(out, 100, 50), 0xffffff);

  PcbView near = {0.7, 0, 0};
  scene_draw(scene, &near, cr, 800, 500);
  check("fallback blurry left", pixel(out, 100, 100), 0xffffff);
  check("fallback blurry middle", pixel(out, 358, 100), 0xffffff);
  check("fallback sharp tiles arrive", wait_for_notifications(base + 6), 1);

  scene_draw(scene, &near, cr, 800, 500);
  check("sharp middle", pixel(out, 358, 100), 0xffffff);
  check("sharp corner", pixel(out, 700, 400), 0xffffff);

  cairo_destroy(cr);
  cairo_surface_destroy(out);
  scene_free(scene);
  remove(TMP_FILE);
  remove(TMP_OVER);
  if (dir != NULL) {
    rmdir(dir);
  }
}

static void test_async_remove(void) {
  memset(white, 255, sizeof(white));
  PcbImage big = {1024, 600, 3, 1024 * 3, white};
  image_save_png(&big, TMP_FILE);
  image_save_png(&big, TMP_OVER);

  PcbScene* scene = scene_create(DISK_DIR);
  scene_set_redraw_callback(scene, notify, NULL);
  scene_set_overview(scene, TMP_OVER);
  double identity[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
  int id = scene_add_layer(scene, TMP_FILE, identity);

  PcbView v = {0.7, 0, 0};
  cairo_surface_t* out = cairo_image_surface_create(CAIRO_FORMAT_RGB24, 800, 500);
  cairo_t* cr = cairo_create(out);
  scene_draw(scene, &v, cr, 800, 500);
  scene_remove_layer(scene, id);
  scene_set_overview(scene, TMP_OVER);
  scene_draw(scene, &v, cr, 800, 500);
  scene_set_redraw_callback(scene, NULL, NULL);
  scene_draw(scene, &v, cr, 800, 500);
  check("remove while loading", pixel(out, 358, 100), 0xffffff);

  cairo_destroy(cr);
  cairo_surface_destroy(out);
  scene_free(scene);
  remove(TMP_FILE);
  remove(TMP_OVER);
  rmdir(DISK_DIR);
}

static int mixed_pixels(cairo_surface_t* out) {
  int mixed = 0;
  for (int y = 10; y < 60; ++y) {
    for (int x = 10; x < 60; ++x) {
      unsigned p = pixel(out, x, y);
      if (p != 0x000000 && p != 0xffffff) {
        mixed++;
      }
    }
  }
  return mixed;
}

static void test_fast_filter(void) {
  for (int i = 0; i < 512 * 512; ++i) {
    unsigned char color = (((i % 512) + (i / 512)) % 2) * 255;
    checker[i * 3] = checker[i * 3 + 1] = checker[i * 3 + 2] = color;
  }
  PcbImage img = {512, 512, 3, 512 * 3, checker};
  image_save_png(&img, TMP_OVER);

  PcbScene* scene = scene_create(NULL);
  scene_set_overview(scene, TMP_OVER);

  PcbView v = {0.8, 0, 0};
  cairo_surface_t* out = cairo_image_surface_create(CAIRO_FORMAT_RGB24, 200, 200);
  cairo_t* cr = cairo_create(out);

  scene_draw(scene, &v, cr, 200, 200);
  check("smooth has gray pixels", mixed_pixels(out) > 0, 1);

  scene_set_fast(scene, 1);
  scene_draw(scene, &v, cr, 200, 200);
  check("fast has no gray pixels", mixed_pixels(out), 0);

  scene_set_fast(scene, 0);
  scene_draw(scene, &v, cr, 200, 200);
  check("smooth again", mixed_pixels(out) > 0, 1);

  cairo_destroy(cr);
  cairo_surface_destroy(out);
  scene_free(scene);
  remove(TMP_OVER);
}

int main(void) {
  unsigned char data[] = {255, 0, 0, 0, 255, 0, 0, 0, 255, 255, 255, 255};
  PcbImage img = {2, 2, 3, 6, data};
  image_save_png(&img, TMP_FILE);

  PcbScene* scene = scene_create(NULL);
  double w, h;
  scene_get_world_size(scene, &w, &h);
  check("empty world", (int)(w + h), 0);
  check("bad path", scene_set_overview(scene, "no_such_file.png") != 0, 1);

  check("load", scene_set_overview(scene, TMP_FILE), 0);
  scene_get_world_size(scene, &w, &h);
  check("world size", (int)(w * 10 + h), 22);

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
  test_perspective();
  test_controls();
  test_big_overview();
  test_tile_seams(NULL);
  test_tile_seams(DISK_DIR);
  test_disk();
  test_async(NULL);
  test_async(DISK_DIR);
  test_async_fallback(NULL);
  test_async_fallback(DISK_DIR);
  test_async_remove();
  test_fast_filter();

  if (failures) {
    printf("%d FAILED\n", failures);
  } else {
    printf("all tests passed\n");
  }
  return failures != 0;
}
