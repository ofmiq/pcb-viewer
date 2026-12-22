#ifndef MATCHING_H
#define MATCHING_H

/**
 * @file matching.h
 * @brief BRIEF descriptor distance and matching.
 * @ingroup core
 */

#include <stdint.h>

#include "corners.h"

typedef struct {
  int query_idx;
  int train_idx;
  int distance;
} Match;

/** @brief Calculate the Hamming distance between two BRIEF descriptors. 
 * @param[in] lhs Input value used by the operation.
 * @param[in] rhs Input value used by the operation.
 * @return Hamming distance between the descriptors.
 */
int brief_hamming_distance(const uint8_t* lhs, const uint8_t* rhs);

/** @brief Match BRIEF descriptors between two images. 
 * @param[in] keys1 Keypoints from the first image.
 * @param[in] desc1 Descriptors from the first image.
 * @param[in] count1 Number of elements in the first input array.
 * @param[in] keys2 Keypoints from the second image.
 * @param[in] desc2 Descriptors from the second image.
 * @param[in] count2 Number of elements in the second input array.
 * @param[out] out_count Receives the number of output elements.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
Match* brief_match_descriptors(const Keypoint* keys1, const Descriptor* desc1, int count1,
                               const Keypoint* keys2, const Descriptor* desc2, int count2,
                               int* out_count);

#endif  // MATCHING_H
