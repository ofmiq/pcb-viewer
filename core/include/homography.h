#ifndef HOMOGRAPHY_H
#define HOMOGRAPHY_H

/**
 * @file homography.h
 * @brief Point normalization and homography estimation using DLT.
 * @ingroup core
 */

#include <gsl/gsl_matrix.h>

#include "corners.h"

/** @brief Forward and inverse transforms used to normalize point coordinates. */
typedef struct {
  gsl_matrix* T;
  gsl_matrix* T_inverse;
} Normalization;

/** @brief Normalize point coordinates for stable homography estimation. 
 * @param[in] points Input point array.
 * @param[in] count Number of input elements.
 * @param[out] normalized_pts_out Receives the output value.
 * @param[out] normalization_out Receives the output value.
 * @return Operation status or computed integer value.
 */
int normalize_points(const Keypoint* points, int count, gsl_matrix* normalized_pts_out,
                     Normalization* normalization_out);

/** @brief Estimate a homography from normalized point correspondences using DLT. 
 * @param[in] points1_norm Normalized points from the first image.
 * @param[in] points2_norm Normalized points from the second image.
 * @param[out] H_out Receives the estimated homography matrix.
 * @return Operation status or computed integer value.
 */
int compute_dlt(const gsl_matrix* points1_norm, const gsl_matrix* points2_norm, gsl_matrix* H_out);

/** @brief Convert a normalized homography to the original coordinate systems. 
 * @param[in] H_norm Normalized homography matrix.
 * @param[in] normalization1 Normalization transform for the first image.
 * @param[in] normalization2 Normalization transform for the second image.
 * @param[out] H_out Receives the estimated homography matrix.
 * @return Operation status or computed integer value.
 */
int denormalize_homography(const gsl_matrix* H_norm, const Normalization* normalization1,
                           const Normalization* normalization2, gsl_matrix* H_out);

/** @brief Estimate a homography from point correspondences. 
 * @param[in] src Source image or input point array.
 * @param[in] dst Destination point array.
 * @param[in] count Number of input elements.
 * @param[out] H_out Receives the estimated homography matrix.
 * @return Operation status or computed integer value.
 */
int compute_homography(const Keypoint* src, const Keypoint* dst, int count, gsl_matrix* H_out);

#endif  // HOMOGRAPHY_H
