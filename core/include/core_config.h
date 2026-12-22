#ifndef CORE_CONFIG_H
#define CORE_CONFIG_H

/**
 * @file core_config.h
 * @brief Configuration constants for image registration.
 * @ingroup core
 */

#define PYRAMID_MAX_LEVELS 12
#define PYRAMID_SCALE_STEP 0.84

#define FAST_ARC_LENGTH 12
#define BRIEF_DESCRIPTOR_BYTES 32
#define BRIEF_HALF_PATCH 15

#define THRESHOLD 24
#define RADIUS 3
#define ORB_K 3000

#define RANSAC_MAX_ITERATIONS 2000
#define RANSAC_MIN_ITERATIONS 20
#define RANSAC_THRESHOLD 2.5
#define RANSAC_CONFIDENCE 0.99
#define RANSAC_MIN_INLIERS 15
#define RANSAC_REFIT_ROUNDS 3
#define RANSAC_SEED 1u
#define RANSAC_MIN_TRIPLE_AREA 10.0

#define REG_WORK_WIDTH 1200
#define REG_DETAIL_BASE_FACTOR 1.0

#endif  // CORE_CONFIG_H
