#ifndef PCB_TILES_H
#define PCB_TILES_H

#define TILE_SIZE 512

typedef struct {
  int tx0, ty0, tx1, ty1;
} TileRange;

TileRange tiles_visible(double x0, double y0, double x1, double y1, int level_w, int level_h);

void tile_rect(int tx, int ty, int level_w, int level_h, int* x, int* y, int* w, int* h);

#endif
