/**
 * @file ransac.c
 * @brief Image processing and feature-based registration implementation.
 * @ingroup core
 */

#include "ransac.h"

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <time.h>

#include "core_config.h"
#include "homography.h"

static uint32_t rng_next(uint32_t* state) {
  uint32_t x = *state;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  *state = x;
  return x;
}

static void load_h(const gsl_matrix* H, double h[9]) {
  for (int i = 0; i < 3; ++i) {
    for (int j = 0; j < 3; ++j) {
      h[3 * i + j] = gsl_matrix_get(H, i, j);
    }
  }
}

static int is_degenerate(const Keypoint* p, double min_area) {
  static const int triples[4][3] = {{0, 1, 2}, {0, 1, 3}, {0, 2, 3}, {1, 2, 3}};

  for (int t = 0; t < 4; ++t) {
    const Keypoint* a = &p[triples[t][0]];
    const Keypoint* b = &p[triples[t][1]];
    const Keypoint* c = &p[triples[t][2]];

    const double cross = ((double)b->x - a->x) * ((double)c->y - a->y) -
                         ((double)b->y - a->y) * ((double)c->x - a->x);
    if (fabs(cross) < min_area) {
      return 1;
    }
  }
  return 0;
}

static int score_model(const double h[9], const Keypoint* src, const Keypoint* dst, int count,
                       double thr2, double* sum_err2, int* inlier_idx) {
  int inliers = 0;
  double sum = 0.0;

  for (int i = 0; i < count; ++i) {
    const double x = src[i].x;
    const double y = src[i].y;

    const double w = h[6] * x + h[7] * y + h[8];
    if (fabs(w) < 1e-12) {
      continue;
    }

    const double px = (h[0] * x + h[1] * y + h[2]) / w;
    const double py = (h[3] * x + h[4] * y + h[5]) / w;

    const double dx = px - dst[i].x;
    const double dy = py - dst[i].y;
    const double err2 = dx * dx + dy * dy;

    if (err2 < thr2) {
      if (inlier_idx) {
        inlier_idx[inliers] = i;
      }
      sum += err2;
      ++inliers;
    }
  }

  *sum_err2 = sum;
  return inliers;
}

static int adaptive_iterations(int best_count, int count, const RansacParams* p) {
  const double w = (double)best_count / count;
  const double pw = w * w * w * w;
  double n;

  if (pw < 1e-12) {
    n = p->max_iterations;
  } else if (pw > 1.0 - 1e-12) {
    n = p->min_iterations;
  } else {
    n = ceil(log(1.0 - p->confidence) / log(1.0 - pw));
  }

  if (n < p->min_iterations) {
    n = p->min_iterations;
  }
  if (n > p->max_iterations) {
    n = p->max_iterations;
  }
  return (int)n;
}

RansacParams ransac_default_params(void) {
  RansacParams p;
  p.max_iterations = RANSAC_MAX_ITERATIONS;
  p.min_iterations = RANSAC_MIN_ITERATIONS;
  p.threshold = RANSAC_THRESHOLD;
  p.confidence = RANSAC_CONFIDENCE;
  p.min_inliers = RANSAC_MIN_INLIERS;
  p.refit_rounds = RANSAC_REFIT_ROUNDS;
  p.seed = RANSAC_SEED;
  p.min_triple_area = RANSAC_MIN_TRIPLE_AREA;
  return p;
}

int ransac_homography(const Keypoint* src, const Keypoint* dst, int count,
                      const RansacParams* params, gsl_matrix* H_out, RansacResult* result) {
  RansacParams defaults;
  if (!params) {
    defaults = ransac_default_params();
    params = &defaults;
  }

  result->inlier_count = 0;
  result->inlier_idx = NULL;
  result->rmse = 0.0;
  result->iterations = 0;

  if (count < 4) {
    return 1;
  }

  const double thr2 = params->threshold * params->threshold;
  uint32_t rng = params->seed ? params->seed : 1u;

  gsl_matrix* H_cur = gsl_matrix_alloc(3, 3);
  gsl_matrix* H_best = gsl_matrix_alloc(3, 3);
  double h[9];

  Keypoint sample_src[4];
  Keypoint sample_dst[4];
  int idx[4];

  int best_count = 0;
  double best_sum = 0.0;

  int max_iter = params->max_iterations;
  if (count == 4) {
    max_iter = 1;
  }

  int it = 0;
  for (; it < max_iter; ++it) {
    for (int k = 0; k < 4; ++k) {
      int unique;
      do {
        idx[k] = (int)(rng_next(&rng) % (uint32_t)count);
        unique = 1;
        for (int m = 0; m < k; ++m) {
          if (idx[m] == idx[k]) {
            unique = 0;
          }
        }
      } while (!unique);

      sample_src[k] = src[idx[k]];
      sample_dst[k] = dst[idx[k]];
    }

    if (is_degenerate(sample_src, params->min_triple_area) ||
        is_degenerate(sample_dst, params->min_triple_area)) {
      continue;
    }

    if (compute_homography(sample_src, sample_dst, 4, H_cur) != GSL_SUCCESS) {
      continue;
    }

    load_h(H_cur, h);
    double sum;
    const int inliers = score_model(h, src, dst, count, thr2, &sum, NULL);

    if (inliers > best_count || (inliers == best_count && inliers > 0 && sum < best_sum)) {
      best_count = inliers;
      best_sum = sum;
      gsl_matrix_memcpy(H_best, H_cur);
      max_iter = adaptive_iterations(best_count, count, params);
    }
  }

  result->iterations = it;

  if (best_count < params->min_inliers) {
    gsl_matrix_free(H_cur);
    gsl_matrix_free(H_best);
    return 1;
  }

  int* cur_idx = (int*)malloc(sizeof(int) * count);
  int* new_idx = (int*)malloc(sizeof(int) * count);
  Keypoint* in_src = (Keypoint*)malloc(sizeof(Keypoint) * count);
  Keypoint* in_dst = (Keypoint*)malloc(sizeof(Keypoint) * count);

  load_h(H_best, h);
  double cur_sum;
  int cur_count = score_model(h, src, dst, count, thr2, &cur_sum, cur_idx);

  for (int round = 0; round < params->refit_rounds; ++round) {
    if (cur_count < 4) {
      break;
    }

    for (int i = 0; i < cur_count; ++i) {
      in_src[i] = src[cur_idx[i]];
      in_dst[i] = dst[cur_idx[i]];
    }

    if (compute_homography(in_src, in_dst, cur_count, H_cur) != GSL_SUCCESS) {
      break;
    }

    load_h(H_cur, h);
    double new_sum;
    const int new_count = score_model(h, src, dst, count, thr2, &new_sum, new_idx);

    if (new_count > cur_count || (new_count == cur_count && new_sum < cur_sum)) {
      gsl_matrix_memcpy(H_best, H_cur);

      int* tmp = cur_idx;
      cur_idx = new_idx;
      new_idx = tmp;

      cur_count = new_count;
      cur_sum = new_sum;
    } else {
      break;
    }
  }

  gsl_matrix_memcpy(H_out, H_best);

  result->inlier_count = cur_count;
  result->inlier_idx = cur_idx;
  result->rmse = sqrt(cur_sum / cur_count);

  free(new_idx);
  free(in_src);
  free(in_dst);
  gsl_matrix_free(H_cur);
  gsl_matrix_free(H_best);

  return 0;
}

void ransac_result_free(RansacResult* result) {
  if (result) {
    free(result->inlier_idx);
    result->inlier_idx = NULL;
    result->inlier_count = 0;
  }
}
