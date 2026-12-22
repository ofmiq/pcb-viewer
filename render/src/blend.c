/**
 * @file blend.c
 * @brief Tiled image rendering and scene management implementation.
 * @ingroup render
 */

#include "blend.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>

static double clamp(double x, double lo, double hi) { return x < lo ? lo : (x > hi ? hi : x); }

static double edge_distance(const double q[8], double x, double y) {
  double d = 1e30;
  for (int i = 0; i < 4; ++i) {
    int j = (i + 1) % 4;
    double dx = q[2 * j] - q[2 * i], dy = q[2 * j + 1] - q[2 * i + 1];
    double len = hypot(dx, dy);
    if (len > 0) {
      d = fmin(d, fabs(dx * (y - q[2 * i + 1]) - dy * (x - q[2 * i])) / len);
    }
  }
  return d;
}

void blend_detail(cairo_surface_t* detail, cairo_surface_t* overview, const cairo_matrix_t* matrix,
                  const double quad[8]) {
  if (!detail || !matrix) {
    return;
  }
  int w = cairo_image_surface_get_width(detail), h = cairo_image_surface_get_height(detail);
  if (w <= 0 || h <= 0 || cairo_image_surface_get_format(detail) != CAIRO_FORMAT_ARGB32) {
    return;
  }
  cairo_surface_flush(detail);
  unsigned char* data = cairo_image_surface_get_data(detail);
  int stride = cairo_image_surface_get_stride(detail);
  double sx[3] = {0}, sy[3] = {0}, sxx[3] = {0}, sxy[3] = {0};
  int n = 0, ow = 0, oh = 0, os = 0;
  unsigned char* od = NULL;
  if (overview && cairo_image_surface_get_format(overview) == CAIRO_FORMAT_RGB24) {
    cairo_surface_flush(overview);
    ow = cairo_image_surface_get_width(overview);
    oh = cairo_image_surface_get_height(overview);
    os = cairo_image_surface_get_stride(overview);
    od = cairo_image_surface_get_data(overview);
  }
  int step = (int)sqrt((double)w * h / 12000.0);
  if (step < 1) step = 1;
  for (int y = 0; od && y < h; y += step)
    for (int x = 0; x < w; x += step) {
      double wx = x + 0.5, wy = y + 0.5;
      cairo_matrix_transform_point(matrix, &wx, &wy);
      if (wx < 0 || wy < 0 || wx >= ow || wy >= oh) {
        continue;
      }
      if (quad && edge_distance(quad, wx, wy) < 2.0) {
        continue;
      }
      uint32_t a = ((uint32_t*)(data + y * stride))[x];
      uint32_t b = ((uint32_t*)(od + (int)wy * os))[(int)wx];
      int av[3], bv[3], valid = 1;
      for (int c = 0; c < 3; c++) {
        av[c] = (a >> (16 - 8 * c)) & 255;
        bv[c] = (b >> (16 - 8 * c)) & 255;
        if (av[c] < 8 || av[c] > 247 || bv[c] < 8 || bv[c] > 247) {
          valid = 0;
        }
      }
      if (!valid) {
        continue;
      }
      for (int c = 0; c < 3; c++) {
        sx[c] += av[c];
        sy[c] += bv[c];
        sxx[c] += av[c] * av[c];
        sxy[c] += av[c] * bv[c];
      }
      n++;
    }
  double gain[3] = {1, 1, 1}, bias[3] = {0, 0, 0};
  if (n >= 32)
    for (int c = 0; c < 3; c++) {
      double mx = sx[c] / n, my = sy[c] / n, var = sxx[c] / n - mx * mx;
      if (var > 25) gain[c] = clamp((sxy[c] / n - mx * my) / var, 0.65, 1.5);
      bias[c] = clamp(my - gain[c] * mx, -40, 40);
    }
  double feather = fmax(1.0, 0.08 * fmin(w, h));
  double world_feather = 0;
  if (quad) {
    double a = hypot(quad[2] - quad[0], quad[3] - quad[1]);
    double b = hypot(quad[6] - quad[0], quad[7] - quad[1]);
    world_feather = fmax(1e-6, 0.08 * fmin(a, b));
  }
  for (int y = 0; y < h; y++) {
    uint32_t* row = (uint32_t*)(data + y * stride);
    for (int x = 0; x < w; x++) {
      double d = fmin(fmin(x + 0.5, w - x - 0.5), fmin(y + 0.5, h - y - 0.5));
      double t = d / feather;
      if (quad) {
        double wx = x + 0.5, wy = y + 0.5;
        cairo_matrix_transform_point(matrix, &wx, &wy);
        t = edge_distance(quad, wx, wy) / world_feather;
        int pos = 0, neg = 0;
        for (int i = 0; i < 4; i++) {
          int j = (i + 1) % 4;
          double cross = (quad[2 * j] - quad[2 * i]) * (wy - quad[2 * i + 1]) -
                         (quad[2 * j + 1] - quad[2 * i + 1]) * (wx - quad[2 * i]);
          if (cross > 0) {
            pos = 1;
          }
          if (cross < 0) {
            neg = 1;
          }
        }
        if (pos && neg) {
          t = 0;
        }
      }
      t = clamp(t, 0, 1);
      t = t * t * (3 - 2 * t);
      unsigned alpha = (unsigned)(255 * t + 0.5);
      uint32_t p = row[x], out = alpha << 24;
      for (int c = 0; c < 3; c++) {
        unsigned v = (unsigned)(clamp(gain[c] * ((p >> (16 - 8 * c)) & 255) + bias[c], 0, 255) *
                                    alpha / 255.0 +
                                0.5);
        out |= v << (16 - 8 * c);
      }
      row[x] = out;
    }
  }
  cairo_surface_mark_dirty(detail);
}
