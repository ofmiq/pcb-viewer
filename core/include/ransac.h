#ifndef RANSAC_H
#define RANSAC_H

/**
 * @file ransac.h
 * @brief Robust homography estimation with RANSAC.
 * @ingroup core
 */

#include <gsl/gsl_matrix.h>

#include "corners.h"

/** @brief Tuning parameters for robust homography estimation. */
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

/** @brief Homography estimation statistics and inlier indices. */
typedef struct {
  int inlier_count;
  int* inlier_idx;
  double rmse;
  int iterations;
} RansacResult;

/** @brief Return the default RANSAC configuration. 
 * @return Default RANSAC configuration.
 */
RansacParams ransac_default_params(void);

/** @brief Estimate a homography robustly and identify inliers. 
 * @param[in] src Source image or input point array.
 * @param[in] dst Destination point array.
 * @param[in] count Number of input elements.
 * @param[in] params RANSAC configuration.
 * @param[out] H_out Receives the estimated homography matrix.
 * @param[in,out] result Receives or identifies the operation result.
 * @return Operation status or computed integer value.
 */
int ransac_homography(const Keypoint* src, const Keypoint* dst, int count,
                      const RansacParams* params, gsl_matrix* H_out, RansacResult* result);

/** @brief Release memory owned by a RANSAC result. 
 * @param[in,out] result Receives or identifies the operation result.
 * @return None.
 */
void ransac_result_free(RansacResult* result);

#endif  // RANSAC_H
