/**
 * @file registration.c
 * @brief Image processing and feature-based registration implementation.
 * @ingroup core
 */

#include "registration.h"

#include <gsl/gsl_matrix.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "core_config.h"
#include "corners.h"
#include "feature_pyramid.h"
#include "image.h"
#include "image_pyramid.h"
#include "levels_results.h"
#include "matching.h"
#include "preprocessing.h"
#include "ransac.h"

#ifndef REG_WORK_WIDTH
#define REG_WORK_WIDTH 1200
#endif
#ifndef REG_DETAIL_BASE_FACTOR
#define REG_DETAIL_BASE_FACTOR 1.0
#endif

struct PcbOverview {
  int raw_w, raw_h;
  PcbImage* work;
  Keypoint* keypoints;
  int count;
  Descriptor* descriptors;
};

static PcbImage* work_pipeline(const PcbImage* rgb, int target_width) {
  PcbImage* scaled = NULL;
  const PcbImage* src = rgb;

  if (target_width < rgb->width) {
    scaled = preprocess_downscale(rgb, target_width);
    if (!scaled) {
      return NULL;
    }
    src = scaled;
  }

  PcbImage* gray = preprocess_grayscale(src);
  if (scaled) {
    image_free(scaled);
  }
  if (!gray) {
    return NULL;
  }

  PcbImage* blurred = preprocess_gaussian_blur(gray);
  image_free(gray);
  return blurred;
}

static Keypoint* find_keypoints(const PcbImage* img, int* out_size) {
  *out_size = 0;

  int raw_size = 0;
  Keypoint* raw = fast_detect(img, THRESHOLD, &raw_size);
  if (!raw || raw_size <= 0) {
    free(raw);
    return NULL;
  }

  int nms_size = 0;
  Keypoint* nms = nms_suppress(raw, raw_size, RADIUS, &nms_size);
  free(raw);
  if (!nms) {
    return NULL;
  }

  Keypoint* top = top_k_select(nms, nms_size, ORB_K, out_size);
  free(nms);
  return top;
}

static int pick_best_level(const LevelResult* lr, int levels) {
  if (!lr || levels <= 0) {
    return -1;
  }
  int best = 0;
  for (int i = 1; i < levels; ++i) {
    if (lr[i].count > lr[best].count) {
      best = i;
    }
  }
  return best;
}

static int build_pairs(const Match* matches, int count, const Keypoint* detail_kps,
                       const Keypoint* overview_kps, Keypoint* src, Keypoint* dst) {
  for (int i = 0; i < count; ++i) {
    const int di = matches[i].train_idx;
    const int oi = matches[i].query_idx;
    if (di < 0 || oi < 0) {
      return -1;
    }
    src[i] = detail_kps[di];
    dst[i] = overview_kps[oi];
  }
  return count;
}

static int project(const double H[9], double x, double y, double* ox, double* oy) {
  const double w = H[6] * x + H[7] * y + H[8];
  if (!isfinite(w) || w < 1e-9) {
    return 0;
  }
  *ox = (H[0] * x + H[1] * y + H[2]) / w;
  *oy = (H[3] * x + H[4] * y + H[5]) / w;
  return isfinite(*ox) && isfinite(*oy);
}

static int homography_usable(const double H[9], int w, int h) {
  for (int i = 0; i < 9; ++i) {
    if (!isfinite(H[i])) {
      return 0;
    }
  }

  const double xs[4] = {0, (double)w, (double)w, 0};
  const double ys[4] = {0, 0, (double)h, (double)h};
  double q[8];
  for (int i = 0; i < 4; ++i) {
    if (!project(H, xs[i], ys[i], &q[2 * i], &q[2 * i + 1])) {
      return 0;
    }
  }

  double sign = 0.0;
  for (int i = 0; i < 4; ++i) {
    const int j = (i + 1) % 4;
    const int k = (i + 2) % 4;
    const double cross = (q[2 * j] - q[2 * i]) * (q[2 * k + 1] - q[2 * j + 1]) -
                         (q[2 * j + 1] - q[2 * i + 1]) * (q[2 * k] - q[2 * j]);
    if (fabs(cross) < 1e-9) {
      return 0;
    }
    if (sign == 0.0) {
      sign = cross;
    }
    if (cross * sign < 0.0) {
      return 0;
    }
  }
  return 1;
}

void pcb_overview_free(PcbOverview* ov) {
  if (!ov) {
    return;
  }
  image_free(ov->work);
  free(ov->keypoints);
  free(ov->descriptors);
  free(ov);
}

PcbOverview* pcb_overview_create(const char* path) {
  if (!path) {
    return NULL;
  }

  PcbImage* raw = image_load(path);
  if (!raw) {
    return NULL;
  }

  PcbOverview* ov = (PcbOverview*)calloc(1, sizeof(*ov));
  if (!ov) {
    image_free(raw);
    return NULL;
  }

  ov->raw_w = raw->width;
  ov->raw_h = raw->height;
  ov->work = work_pipeline(raw, REG_WORK_WIDTH);
  image_free(raw);

  if (ov->work) {
    ov->keypoints = find_keypoints(ov->work, &ov->count);
  }
  if (ov->keypoints) {
    ov->descriptors = brief_compute_descriptors(ov->work, ov->keypoints, ov->count);
  }

  if (!ov->descriptors) {
    pcb_overview_free(ov);
    return NULL;
  }
  return ov;
}

void pcb_overview_get_size(const PcbOverview* ov, int* width, int* height) {
  *width = ov ? ov->raw_w : 0;
  *height = ov ? ov->raw_h : 0;
}

int pcb_register(const PcbOverview* ov, const char* detail_path, RegistrationResult* res) {
  memset(res, 0, sizeof(*res));
  res->level = -1;
  if (!ov || !detail_path) {
    return -1;
  }

  PcbImage* raw = NULL;
  PcbImage* base = NULL;
  ImagePyramid* pyramid = NULL;
  FeaturePyramid* features = NULL;
  LevelResult* results = NULL;
  Keypoint* src = NULL;
  Keypoint* dst = NULL;
  gsl_matrix* H_work = NULL;
  RansacResult rr;
  rr.inlier_count = 0;
  rr.inlier_idx = NULL;
  rr.rmse = 0.0;
  rr.iterations = 0;

  raw = image_load(detail_path);
  if (!raw) {
    return -1;
  }
  res->detail_w = raw->width;
  res->detail_h = raw->height;

  const PcbImage* base_src = raw;
  const double s0 = (double)ov->work->width / ov->raw_w;
  int base_w = (int)(raw->width * s0 * REG_DETAIL_BASE_FACTOR + 0.5);
  if (base_w > raw->width) {
    base_w = raw->width;
  }
  if (base_w < 4 * BRIEF_HALF_PATCH) {
    goto done;
  }

  if (base_w < raw->width) {
    base = preprocess_downscale(raw, base_w);
    if (!base) {
      goto done;
    }
    base_src = base;
  }

  pyramid = build_image_pyramid(base_src);
  if (!pyramid) {
    goto done;
  }
  features = build_feature_pyramid(pyramid);
  if (!features) {
    goto done;
  }
  results = compute_levels_results(ov->keypoints, ov->descriptors, ov->count, features);
  if (!results) {
    goto done;
  }

  const int best = pick_best_level(results, features->count);
  if (best < 0) {
    goto done;
  }
  res->level = best;

  const PcbImage* level_img = pyramid->images[best];
  const int n = results[best].count;
  res->matches = n;
  if (n < 4) {
    goto done;
  }

  src = (Keypoint*)malloc(sizeof(Keypoint) * (size_t)n);
  dst = (Keypoint*)malloc(sizeof(Keypoint) * (size_t)n);
  H_work = gsl_matrix_alloc(3, 3);
  if (!src || !dst || !H_work) {
    goto done;
  }
  if (build_pairs(results[best].matches, n, features->levels[best].keypoints, ov->keypoints, src,
                  dst) < 0) {
    goto done;
  }

  const RansacParams params = ransac_default_params();
  if (ransac_homography(src, dst, n, &params, H_work, &rr) != 0) {
    goto done;
  }

  res->inliers = rr.inlier_count;
  res->rmse = rr.rmse;

  const double so[3] = {(double)ov->work->width / ov->raw_w, (double)ov->work->height / ov->raw_h,
                        1.0};
  const double sd[3] = {(double)level_img->width / raw->width,
                        (double)level_img->height / raw->height, 1.0};
  for (int i = 0; i < 3; ++i) {
    for (int j = 0; j < 3; ++j) {
      res->H[3 * i + j] = gsl_matrix_get(H_work, i, j) * sd[j] / so[i];
    }
  }

  if (res->H[8] != 0.0 && fabs(res->H[8] - 1.0) > 1e-12) {
    const double k = res->H[8];
    for (int i = 0; i < 9; ++i) {
      res->H[i] /= k;
    }
  }

  res->ok = homography_usable(res->H, raw->width, raw->height);

done:
  ransac_result_free(&rr);
  if (H_work) {
    gsl_matrix_free(H_work);
  }
  free(src);
  free(dst);
  free_levels_results(results, features ? features->count : 0);
  free_feature_pyramid(features);
  free_image_pyramid(pyramid);
  image_free(base);
  image_free(raw);
  return res->ok ? 0 : -1;
}
