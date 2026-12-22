#ifndef LEVELS_RESULTS_H
#define LEVELS_RESULTS_H

/**
 * @file levels_results.h
 * @brief Matching results across feature-pyramid levels.
 * @ingroup core
 */

#include "feature_pyramid.h"
#include "matching.h"

/** @brief Descriptor matches for one pyramid level. */
typedef struct {
  Match* matches;
  int count;
} LevelResult;

/** @brief Match detail features against each overview pyramid level. 
 * @param[in] keypoints Input keypoint array.
 * @param[in] descriptors Input descriptor array.
 * @param[in] size Number of input elements.
 * @param[in] feature_pyramid Input value used by the operation.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
LevelResult* compute_levels_results(const Keypoint* keypoints, const Descriptor* descriptors,
                                    int size, const FeaturePyramid* feature_pyramid);

/** @brief Release per-level matching results. 
 * @param[in] levels_result Input value used by the operation.
 * @param[in] count Number of input elements.
 * @return None.
 */
void free_levels_results(LevelResult* levels_result, int count);

#endif  // LEVELS_RESULTS_H
