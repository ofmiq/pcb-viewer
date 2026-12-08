#define _POSIX_C_SOURCE 200809L

#include <pthread.h>
#include <stdio.h>
#include <time.h>

#include "loader.h"

static int failures = 0;
static int notified = 0;
static pthread_mutex_t notified_lock = PTHREAD_MUTEX_INITIALIZER;

static void check(const char* name, long got, long expected) {
  int ok = got == expected;
  if (!ok) {
    failures++;
  }
  printf("%s %s: got %ld, expected %ld\n", ok ? "OK  " : "FAIL", name, got, expected);
}

static void sleep_ms(int ms) {
  struct timespec t = {0, ms * 1000000L};
  nanosleep(&t, NULL);
}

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
  for (int i = 0; i < 5000; ++i) {
    if (notified_count() >= count) {
      return 1;
    }
    sleep_ms(1);
  }
  return 0;
}

static Picture* make_picture(int w, int h, int owner) {
  return picture_create(cairo_image_surface_create(CAIRO_FORMAT_RGB24, w, h), owner, NULL);
}

static void request_all(Loader* l, Picture* p, int owner) {
  for (int ty = 0; ty < 4; ++ty) {
    for (int tx = 0; tx < 6; ++tx) {
      TileKey key = {owner, 0, tx, ty};
      loader_request(l, p, key);
    }
  }
}

int main(void) {
  Loader* loader = loader_create(notify, NULL);
  check("created", loader != NULL, 1);

  Picture* small = make_picture(600, 400, 5);
  TileKey key = {5, 0, 0, 0};
  check("request", loader_request(loader, small, key), 1);
  check("notified", wait_for_notifications(1), 1);

  TileKey got_key = {0, 0, 0, 0};
  cairo_surface_t* tile = loader_take(loader, &got_key);
  check("take", tile != NULL, 1);
  if (tile) {
    check("tile width", cairo_image_surface_get_width(tile), 513);
    check("tile height", cairo_image_surface_get_height(tile), 400);
    check("tile key", got_key.owner == 5 && got_key.tx == 0 && got_key.ty == 0, 1);
  }
  cairo_surface_destroy(tile);
  check("nothing more", loader_take(loader, &got_key) == NULL, 1);

  Picture* big = make_picture(3000, 2000, 9);
  request_all(loader, big, 9);
  loader_cancel_owner(loader, 9);
  sleep_ms(50);
  int leftovers = 0;
  cairo_surface_t* extra;
  while ((extra = loader_take(loader, &got_key)) != NULL) {
    cairo_surface_destroy(extra);
    leftovers++;
  }
  check("cancelled owner delivers nothing", leftovers, 0);

  request_all(loader, big, 9);
  loader_free(loader);
  picture_free(big);
  picture_free(small);

  if (failures) {
    printf("%d FAILED\n", failures);
  } else {
    printf("all tests passed\n");
  }
  return failures != 0;
}
