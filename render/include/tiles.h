#ifndef PCB_TILES_H
#define PCB_TILES_H

/**
 * @file tiles.h
 * @brief Tile-range calculations and tile geometry.
 * @ingroup render
 */

/** @brief Inclusive range of tile coordinates. */
typedef struct {
  int tx0;
  int ty0;
  int tx1;
  int ty1;
} TileRange;

/** @brief Calculate the tile range intersecting a visible rectangle. 
 * @param[in] x0 Left coordinate of the rectangle.
 * @param[in] y0 Top coordinate of the rectangle.
 * @param[in] x1 Right coordinate of the rectangle.
 * @param[in] y1 Bottom coordinate of the rectangle.
 * @param[in] level_w Pyramid-level width in pixels.
 * @param[in] level_h Pyramid-level height in pixels.
 * @return Visible tile range.
 */
TileRange tiles_visible(double x0, double y0, double x1, double y1, int level_w, int level_h);

/** @brief Get the pixel rectangle covered by a tile. 
 * @param[in] tx Tile column index.
 * @param[in] ty Tile row index.
 * @param[in] level_w Pyramid-level width in pixels.
 * @param[in] level_h Pyramid-level height in pixels.
 * @param[out] x X coordinate.
 * @param[out] y Y coordinate.
 * @param[out] w Receives the width in world coordinates.
 * @param[out] h Receives the height in world coordinates.
 * @return None.
 */
void tile_rect(int tx, int ty, int level_w, int level_h, int* x, int* y, int* w, int* h);

#endif
