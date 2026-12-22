#ifndef IMAGE_PYRAMID
#define IMAGE_PYRAMID

/**
 * @file image_pyramid.h
 * @brief Multi-scale image pyramid construction.
 * @ingroup core
 */

#include "core_config.h"
#include "image.h"

/** @brief Image levels and their scale factors. */
typedef struct {
  PcbImage* images[PYRAMID_MAX_LEVELS];
  double scale_factors[PYRAMID_MAX_LEVELS];
  int count;
} ImagePyramid;

/** @brief Build a multi-resolution pyramid from an image. 
 * @param[in] src Source image or input point array.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
ImagePyramid* build_image_pyramid(const PcbImage* src);

/** @brief Release all images in an image pyramid. 
 * @param[in] image_pyramidp Input value used by the operation.
 * @return None.
 */
void free_image_pyramid(ImagePyramid* image_pyramidp);

#endif  // IMAGE_PYRAMID
