#ifndef IMAGE_UTILS_H
#define IMAGE_UTILS_H

/**
 * @file image_utils.h
 * @brief Image conversion and keypoint visualization helpers.
 * @ingroup core
 */

#include "corners.h"
#include "image.h"

/** @brief Convert a grayscale image to RGB. 
 * @param[in] src Source image or input point array.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
PcbImage* grayscale_to_rgb(const PcbImage* src);

/** @brief Draw keypoint markers onto an image. 
 * @param[in] src Source image or input point array.
 * @param[in] keypoints Input keypoint array.
 * @param[in] count Number of input elements.
 * @return None.
 */
void draw_keypoints(PcbImage* src, const Keypoint* keypoints, int count);

#endif  // IMAGE_UTILS_H
