/**
 * @file warp.c
 * @brief Tiled image rendering and scene management implementation.
 * @ingroup render
 */

#include "warp.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>

#include "render_config.h"

int warp_is_affine(const double H[9]) { return fabs(H[6]) < EPS && fabs(H[7]) < EPS; }

int warp_project(const double H[9], double x, double y, double* wx, double* wy) {
  double w = H[6] * x + H[7] * y + H[8];
  if (w < EPS) {
    return 0;
  }
  *wx = (H[0] * x + H[1] * y + H[2]) / w;
  *wy = (H[3] * x + H[4] * y + H[5]) / w;
  return 1;
}

int warp_quad(const double H[9], int width, int height, double quad[8]) {
  double xs[4] = {0, width, width, 0};
  double ys[4] = {0, 0, height, height};
  for (int i = 0; i < 4; ++i) {
    if (!warp_project(H, xs[i], ys[i], &quad[2 * i], &quad[2 * i + 1])) {
      return 0;
    }
  }

  double sign = 0;
  for (int i = 0; i < 4; ++i) {
    int j = (i + 1) % 4;
    int k = (i + 2) % 4;
    double cross = (quad[2 * j] - quad[2 * i]) * (quad[2 * k + 1] - quad[2 * j + 1]) -
                   (quad[2 * j + 1] - quad[2 * i + 1]) * (quad[2 * k] - quad[2 * j]);
    if (fabs(cross) < EPS) {
      return 0;
    }
    if (sign == 0) {
      sign = cross;
    }
    if (cross * sign < 0) {
      return 0;
    }
  }
  return 1;
}

static int invert(const double m[9], double inv[9]) {
  double a = m[4] * m[8] - m[5] * m[7];
  double b = m[5] * m[6] - m[3] * m[8];
  double c = m[3] * m[7] - m[4] * m[6];
  double det = m[0] * a + m[1] * b + m[2] * c;
  if (fabs(det) < EPS) {
    return 0;
  }

  inv[0] = a / det;
  inv[1] = (m[2] * m[7] - m[1] * m[8]) / det;
  inv[2] = (m[1] * m[5] - m[2] * m[4]) / det;
  inv[3] = b / det;
  inv[4] = (m[0] * m[8] - m[2] * m[6]) / det;
  inv[5] = (m[2] * m[3] - m[0] * m[5]) / det;
  inv[6] = c / det;
  inv[7] = (m[1] * m[6] - m[0] * m[7]) / det;
  inv[8] = (m[0] * m[4] - m[1] * m[3]) / det;
  return 1;
}

static double quad_area(const double q[8]) {
  double sum = 0;
  for (int i = 0; i < 4; ++i) {
    int j = (i + 1) % 4;
    sum += q[2 * i] * q[2 * j + 1] - q[2 * j] * q[2 * i + 1];
  }
  return fabs(sum) / 2;
}

static uint32_t sample(const unsigned char* data, int stride, int w, int h, double x, double y) {
  x -= 0.5;
  y -= 0.5;
  int x0 = (int)floor(x);
  int y0 = (int)floor(y);
  double fx = x - x0;
  double fy = y - y0;

  int xs[2] = {x0 < 0 ? 0 : (x0 >= w ? w - 1 : x0),
               x0 + 1 < 0 ? 0 : (x0 + 1 >= w ? w - 1 : x0 + 1)};
  int ys[2] = {y0 < 0 ? 0 : (y0 >= h ? h - 1 : y0),
               y0 + 1 < 0 ? 0 : (y0 + 1 >= h ? h - 1 : y0 + 1)};
  double weights[4] = {(1 - fx) * (1 - fy), fx * (1 - fy), (1 - fx) * fy, fx * fy};

  double r = 0, g = 0, b = 0;
  for (int i = 0; i < 4; ++i) {
    const uint32_t* row = (const uint32_t*)(data + ys[i / 2] * stride);
    uint32_t p = row[xs[i % 2]];
    r += weights[i] * ((p >> 16) & 255);
    g += weights[i] * ((p >> 8) & 255);
    b += weights[i] * (p & 255);
  }
  return ((uint32_t)(r + 0.5) << 16) | ((uint32_t)(g + 0.5) << 8) | (uint32_t)(b + 0.5);
}

cairo_surface_t* warp_surface(cairo_surface_t* src, const double H[9], const double quad[8],
                              cairo_matrix_t* placement) {
  if (src == NULL || H == NULL || quad == NULL || placement == NULL) {
    return NULL;
  }

  double inv[9];
  if (!invert(H, inv)) {
    return NULL;
  }

  int src_w = cairo_image_surface_get_width(src);
  int src_h = cairo_image_surface_get_height(src);
  double area = quad_area(quad);
  if (area < EPS) {
    return NULL;
  }

  double min_x = quad[0], max_x = quad[0], min_y = quad[1], max_y = quad[1];
  for (int i = 1; i < 4; ++i) {
    if (quad[2 * i] < min_x) {
      min_x = quad[2 * i];
    }
    if (quad[2 * i] > max_x) {
      max_x = quad[2 * i];
    }
    if (quad[2 * i + 1] < min_y) {
      min_y = quad[2 * i + 1];
    }
    if (quad[2 * i + 1] > max_y) {
      max_y = quad[2 * i + 1];
    }
  }

  /* Keep about one result pixel per photo pixel, but not more than the limits allow. */
  double scale = sqrt((double)src_w * src_h / area);
  double box_w = max_x - min_x;
  double box_h = max_y - min_y;
  if (box_w * scale > MAX_SIDE) {
    scale = MAX_SIDE / box_w;
  }
  if (box_h * scale > MAX_SIDE) {
    scale = MAX_SIDE / box_h;
  }
  if (box_w * scale * box_h * scale > MAX_PIXELS) {
    scale = sqrt(MAX_PIXELS / (box_w * box_h));
  }

  int out_w = (int)ceil(box_w * scale);
  int out_h = (int)ceil(box_h * scale);
  if (out_w < 1) {
    out_w = 1;
  }
  if (out_h < 1) {
    out_h = 1;
  }

  cairo_surface_t* out = cairo_image_surface_create(CAIRO_FORMAT_RGB24, out_w, out_h);
  if (cairo_surface_status(out) != CAIRO_STATUS_SUCCESS) {
    cairo_surface_destroy(out);
    return NULL;
  }

  cairo_surface_flush(src);
  const unsigned char* src_data = cairo_image_surface_get_data(src);
  int src_stride = cairo_image_surface_get_stride(src);
  unsigned char* out_data = cairo_image_surface_get_data(out);
  int out_stride = cairo_image_surface_get_stride(out);

  for (int v = 0; v < out_h; ++v) {
    uint32_t* row = (uint32_t*)(out_data + v * out_stride);
    double wy = min_y + (v + 0.5) / scale;
    for (int u = 0; u < out_w; ++u) {
      double wx = min_x + (u + 0.5) / scale;
      double w = inv[6] * wx + inv[7] * wy + inv[8];
      double sx = (inv[0] * wx + inv[1] * wy + inv[2]) / w;
      double sy = (inv[3] * wx + inv[4] * wy + inv[5]) / w;
      if (fabs(w) < EPS || sx < 0 || sy < 0 || sx > src_w || sy > src_h) {
        row[u] = 0;
      } else {
        row[u] = sample(src_data, src_stride, src_w, src_h, sx, sy);
      }
    }
  }

  cairo_surface_mark_dirty(out);
  cairo_matrix_init(placement, 1 / scale, 0, 0, 1 / scale, min_x, min_y);
  return out;
}
