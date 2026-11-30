#ifndef PCB_TILES_H
#define PCB_TILES_H

#define TILE_SIZE 512

/* Tiles of one picture level, tx0..tx1 and ty0..ty1 are included.
   Empty if tx1 < tx0 or ty1 < ty0. */
typedef struct {
  int tx0, ty0, tx1, ty1;
} TileRange;

/* Tiles that touch the rectangle (x0, y0)-(x1, y1) given in level pixels. */
TileRange tiles_visible(double x0, double y0, double x1, double y1, int level_w, int level_h);

/* Position and size of a tile in level pixels, edge tiles are smaller. */
void tile_rect(int tx, int ty, int level_w, int level_h, int* x, int* y, int* w, int* h);

#endif  // PCB_TILES_H
