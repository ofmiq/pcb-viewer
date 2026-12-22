#ifndef RENDER_CONFIG_H
#define RENDER_CONFIG_H

/**
 * @file render_config.h
 * @brief Limits and tuning constants for the rendering subsystem.
 * @ingroup render
 */

#define _POSIX_C_SOURCE 200809L

#define MAX_LEVELS 16
#define MAX_TILE_SIDE 4096
#define MAX_PIXELS 36000000.0

#define MAX_SIDE 16384.0
#define MIN_SIZE 256

#define OVERVIEW_OWNER -1

#define CACHE_BYTES (256L * 1024 * 1024)

#define TILE_SIZE 512

#define VIEW_MIN_SCALE 0.001
#define VIEW_MAX_SCALE 100.0

#define EPS 1e-9

#endif  // RENDER_CONFIG_H
