#ifndef IMAGE_H
#define IMAGE_H

/**
 * @file image.h
 * @brief Image data structure and image file I/O.
 * @ingroup core
 */

#include <stdint.h>

/** @brief Image pixels and their dimensions, channel count and row stride. */
typedef struct {
  int width;
  int height;
  int channels;
  int stride;  // assumed: stride = width * channels
  uint8_t* data;
} PcbImage;

/** @brief Load an image from a file. 
 * @param[in] filename Image file path.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
PcbImage* image_load(const char* filename);

/** @brief Release an image and its pixel buffer. 
 * @param[in] img Source image.
 * @return None.
 */
void image_free(PcbImage* img);

/** @brief Write an image as a PNG file. 
 * @param[in] img Source image.
 * @param[in] filename Image file path.
 * @return Operation status or computed integer value.
 */
int image_save_png(const PcbImage* img, const char* filename);

#endif  // IMAGE_H
