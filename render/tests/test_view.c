#include <math.h>
#include <stdio.h>

#include "pcb/view.h"

static int failures = 0;

static void check(const char* name, double got, double expected) {
  int ok = fabs(got - expected) < 1e-9;
  if (!ok) failures++;
  printf("%s %s: got %f, expected %f\n", ok ? "OK  " : "FAIL", name, got, expected);
}

static void test_transforms(void) {
  PcbView v = {2, 10, 20};
  double sx, sy, wx, wy;

  view_world_to_screen(&v, 20, 20, &sx, &sy);
  check("world_to_screen x", sx, 50);
  check("world_to_screen y", sy, 60);

  view_screen_to_world(&v, 50, 60, &wx, &wy);
  check("screen_to_world x", wx, 20);
  check("screen_to_world y", wy, 20);

  view_screen_to_world(&v, 123, 77, &wx, &wy);
  view_world_to_screen(&v, wx, wy, &sx, &sy);
  check("roundtrip x", sx, 123);
  check("roundtrip y", sy, 77);
}

static void test_pan(void) {
  PcbView v = {2, 10, 20};
  view_pan(&v, 5, -7);
  check("pan tx", v.tx, 15);
  check("pan ty", v.ty, 13);
  check("pan scale", v.scale, 2);
}

static void test_zoom(void) {
  PcbView v = {1, 0, 0};
  view_zoom_at(&v, 100, 100, 2);
  check("zoom scale", v.scale, 2);
  check("zoom tx", v.tx, -100);
  check("zoom ty", v.ty, -100);

  PcbView w = {1.5, 30, -40};
  double wx0, wy0, wx1, wy1;
  view_screen_to_world(&w, 210, 95, &wx0, &wy0);
  view_zoom_at(&w, 210, 95, 1.7);
  view_screen_to_world(&w, 210, 95, &wx1, &wy1);
  check("invariant x", wx1, wx0);
  check("invariant y", wy1, wy0);

  PcbView hi = {99, 0, 0};
  view_zoom_at(&hi, 10, 20, 10);
  check("clamp max", hi.scale, 100);
  PcbView lo = {0.002, 0, 0};
  view_zoom_at(&lo, 10, 20, 0.01);
  check("clamp min", lo.scale, 0.001);
}

static void test_fit(void) {
  PcbView v;
  view_fit(&v, 6000, 8000, 1000, 800);
  check("fit scale", v.scale, 0.1);
  check("fit tx", v.tx, 200);
  check("fit ty", v.ty, 0);

  view_fit(&v, 100, 100, 400, 200);
  check("fit2 scale", v.scale, 2);
  check("fit2 tx", v.tx, 100);
  check("fit2 ty", v.ty, 0);

  view_fit(&v, 0, 0, 400, 200);
  check("fit degenerate", v.scale, 1);
}

static void test_clamp(void) {
  // world 1000x500 at scale 2 is 2000x1000, window 800x600
  PcbView v = {2, 50, -900};
  view_clamp(&v, 1000, 500, 800, 600);
  check("clamp tx too right", v.tx, 0);
  check("clamp ty too far", v.ty, -400);

  v = (PcbView){2, -5000, 10};
  view_clamp(&v, 1000, 500, 800, 600);
  check("clamp tx too left", v.tx, -1200);
  check("clamp ty top", v.ty, 0);

  // world smaller than window: centered
  v = (PcbView){1, 7, 9};
  view_clamp(&v, 200, 100, 800, 600);
  check("center tx", v.tx, 300);
  check("center ty", v.ty, 250);
}

static void test_sees_rect(void) {
  // world (0,0)-(10,10) is screen (10,20)-(30,40)
  PcbView v = {2, 10, 20};
  check("sees inside", view_sees_rect(&v, 100, 100, 0, 0, 10, 10), 1);
  check("sees partly", view_sees_rect(&v, 100, 100, -3, -3, 1, 1), 1);
  check("sees left of window", view_sees_rect(&v, 100, 100, -10, 0, -5, 10), 0);
  check("sees right of window", view_sees_rect(&v, 100, 100, 50, 0, 60, 10), 0);
  check("sees below window", view_sees_rect(&v, 100, 100, 0, 40, 10, 50), 0);
  check("sees huge rect", view_sees_rect(&v, 100, 100, -1000, -1000, 1000, 1000), 1);
}

int main(void) {
  test_transforms();
  test_pan();
  test_zoom();
  test_fit();
  test_clamp();
  test_sees_rect();
  if (failures) printf("%d FAILED\n", failures);
  else printf("all tests passed\n");
  return failures != 0;
}
