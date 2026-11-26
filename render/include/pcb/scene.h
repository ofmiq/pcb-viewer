#ifndef PCB_SCENE_H
#define PCB_SCENE_H

#include <cairo.h>

#include "pcb/view.h"

typedef struct PcbScene PcbScene;

PcbScene* scene_create(void);
void scene_free(PcbScene* s);

/* Load the overview photo, it defines the world. Returns 0 on success. */
int scene_set_overview(PcbScene* s, const char* path);

/* Add a photo on top of the overview. H is a 3x3 matrix (row by row) that
   maps photo pixels to world pixels. Returns layer id, -1 on error. */
int scene_add_layer(PcbScene* s, const char* path, const double H[9]);

/* World size in pixels, (0, 0) while there is no overview. */
void scene_get_world_size(const PcbScene* s, double* w, double* h);

/* Call only from the main thread, in the draw handler. */
void scene_draw(PcbScene* s, const PcbView* v, cairo_t* cr, int width, int height);

#endif  // PCB_SCENE_H
