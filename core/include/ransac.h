#ifndef RANSAC_H
#define RANSAC_H

#include <gsl/gsl_matrix.h>

#include "corners.h"

typedef struct {
  int max_iterations;
  int min_iterations;
  double threshold;
  double confidence;
  int min_inliers;
  int refit_rounds;
  unsigned int seed;
  double min_triple_area;
} RansacParams;

typedef struct {
  int inlier_count;
  int* inlier_idx;
  double rmse;
  int iterations;
} RansacResult;

RansacParams ransac_default_params(void);

int ransac_homography(const Keypoint* src, const Keypoint* dst, int count,
                      const RansacParams* params, gsl_matrix* H_out, RansacResult* result);

void ransac_result_free(RansacResult* result);

#endif  // RANSAC_H
