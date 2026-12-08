#ifndef PCB_TILES_H
#define PCB_TILES_H

typedef struct {
  int tx0;
  int ty0;
  int tx1;
  int ty1;
} TileRange;

TileRange tiles_visible(double x0, double y0, double x1, double y1, int level_w, int level_h);

void tile_rect(int tx, int ty, int level_w, int level_h, int* x, int* y, int* w, int* h);

#endif
