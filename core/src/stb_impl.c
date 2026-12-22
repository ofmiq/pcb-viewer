/**
 * @file stb_impl.c
 * @brief Image processing and feature-based registration implementation.
 * @ingroup core
 */

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
extern int stbi_write_png_compression_level;
extern int stbi_write_force_png_filter;
