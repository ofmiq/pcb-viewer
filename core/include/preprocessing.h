#ifndef PREPROCESSING_H
#define PREPROCESSING_H

/**
 * @file preprocessing.h
 * @brief Image preprocessing operations used by registration.
 * @ingroup core
 */

#include "image.h"

/** @brief Convert an image to grayscale for feature extraction. 
 * @param[in] src Source image or input point array.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
PcbImage* preprocess_grayscale(const PcbImage* src);

/** @brief Resize an image to the requested width. 
 * @param[in] src Source image or input point array.
 * @param[in] target_width Image dimension in pixels.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
PcbImage* preprocess_downscale(const PcbImage* src, const int target_width);

/** @brief Apply Gaussian smoothing to an image. 
 * @param[in] src Source image or input point array.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
PcbImage* preprocess_gaussian_blur(const PcbImage* src);

#endif  // PREPROCESSING_H
