#ifndef FEATURE_PYRAMID_H
#define FEATURE_PYRAMID_H

/**
 * @file feature_pyramid.h
 * @brief Multi-scale keypoint and descriptor extraction.
 * @ingroup core
 */

#include "corners.h"
#include "image_pyramid.h"

/** @brief Keypoints and descriptors extracted at one pyramid level. */
typedef struct {
  Keypoint* keypoints;
  Descriptor* descriptors;
  int count;
} FeatureSet;

/** @brief Feature sets extracted across image scales. */
typedef struct {
  FeatureSet levels[PYRAMID_MAX_LEVELS];
  int count;
} FeaturePyramid;

/** @brief Extract keypoints and descriptors at every image-pyramid level. 
 * @param[in] image_pyramid Input value used by the operation.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
FeaturePyramid* build_feature_pyramid(const ImagePyramid* image_pyramid);

/** @brief Release a feature pyramid and its descriptors. 
 * @param[in] feature_pyramid Input value used by the operation.
 * @return None.
 */
void free_feature_pyramid(FeaturePyramid* feature_pyramid);

#endif  // FEATURE_PYRAMID_H
