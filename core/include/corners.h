#ifndef FEATURES_H
#define FEATURES_H

/**
 * @file corners.h
 * @brief FAST corner detection, non-maximum suppression and BRIEF descriptors.
 * @ingroup core
 */

#include "core_config.h"
#include "image.h"

/** @brief Detected image feature with position and response strength. */
typedef struct {
  int x;
  int y;
  double score;
  double angle;
} Keypoint;

/** @brief Fixed-length binary BRIEF descriptor. */
typedef struct {
  uint8_t bytes[BRIEF_DESCRIPTOR_BYTES];
} Descriptor;

/** @brief Pixel intensity relation used by the FAST corner test. */
typedef enum { PIXEL_SIMILAR = 0, PIXEL_LIGHTER = 1, PIXEL_DARKER = 2 } PixelState;

/** @brief Detect FAST corners in an image. 
 * @param[in] img Source image.
 * @param[in] threshold Detection or matching threshold.
 * @param[out] count_out Receives the number of detected elements.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
Keypoint* fast_detect(const PcbImage* img, int threshold, int* count_out);

/** @brief Remove nearby corners using non-maximum suppression. 
 * @param[in] keypoints Input keypoint array.
 * @param[in] count Number of input elements.
 * @param[in] radius Non-maximum suppression radius in pixels.
 * @param[out] out_count Receives the number of output elements.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
Keypoint* nms_suppress(const Keypoint* keypoints, int count, int radius, int* out_count);

/** @brief Keep the strongest keypoints up to a fixed limit. 
 * @param[in] keypoints Input keypoint array.
 * @param[in] count Number of input elements.
 * @param[in] k Maximum number of keypoints to retain.
 * @param[out] out_count Receives the number of output elements.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
Keypoint* top_k_select(const Keypoint* keypoints, int count, int k, int* out_count);

/** @brief Compute BRIEF descriptors for keypoints. 
 * @param[in] img Source image.
 * @param[in,out] keypoints Input keypoint array.
 * @param[in] count Number of input elements.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
Descriptor* brief_compute_descriptors(const PcbImage* img, Keypoint* keypoints, int count);

#endif  // FEATURES_H
