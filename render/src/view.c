/**
 * @file view.c
 * @brief Tiled image rendering and scene management implementation.
 * @ingroup render
 */

#include "view.h"

#include "render_config.h"

void view_fit(PcbView* v, double world_w, double world_h, int width, int height) {
  if (world_w <= 0 || world_h <= 0 || width <= 0 || height <= 0) {
    v->scale = 1;
    v->tx = 0;
    v->ty = 0;
    return;
  }

  double sx = width / world_w;
  double sy = height / world_h;
  v->scale = sx < sy ? sx : sy;
  v->tx = (width - world_w * v->scale) / 2;
  v->ty = (height - world_h * v->scale) / 2;
}

void view_zoom_at(PcbView* v, double screen_x, double screen_y, double factor) {
  double new_scale = v->scale * factor;
  if (new_scale < VIEW_MIN_SCALE) {
    new_scale = VIEW_MIN_SCALE;
  }
  if (new_scale > VIEW_MAX_SCALE) {
    new_scale = VIEW_MAX_SCALE;
  }

  double k = new_scale / v->scale;
  v->tx = screen_x - (screen_x - v->tx) * k;
  v->ty = screen_y - (screen_y - v->ty) * k;
  v->scale = new_scale;
}

void view_pan(PcbView* v, double dx, double dy) {
  v->tx += dx;
  v->ty += dy;
}

static double clamp_axis(double t, double world_size, double scale, int window_size) {
  double size = world_size * scale;
  if (size <= window_size) {
    return (window_size - size) / 2;
  }
  if (t > 0) {
    t = 0;
  }
  if (t < window_size - size) {
    t = window_size - size;
  }
  return t;
}

void view_clamp(PcbView* v, double world_w, double world_h, int width, int height) {
  v->tx = clamp_axis(v->tx, world_w, v->scale, width);
  v->ty = clamp_axis(v->ty, world_h, v->scale, height);
}

void view_screen_to_world(const PcbView* v, double sx, double sy, double* wx, double* wy) {
  *wx = (sx - v->tx) / v->scale;
  *wy = (sy - v->ty) / v->scale;
}

void view_world_to_screen(const PcbView* v, double wx, double wy, double* sx, double* sy) {
  *sx = wx * v->scale + v->tx;
  *sy = wy * v->scale + v->ty;
}

int view_sees_rect(const PcbView* v, int width, int height, double x0, double y0, double x1,
                   double y1) {
  double sx0, sy0, sx1, sy1;
  view_world_to_screen(v, x0, y0, &sx0, &sy0);
  view_world_to_screen(v, x1, y1, &sx1, &sy1);
  return sx1 > 0 && sx0 < width && sy1 > 0 && sy0 < height;
}
