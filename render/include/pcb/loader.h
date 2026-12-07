#ifndef PCB_LOADER_H
#define PCB_LOADER_H

#include <cairo.h>

#include "pcb/cache.h"
#include "pcb/picture.h"

typedef struct Loader Loader;

Loader* loader_create(void (*notify)(void* user), void* user);
void loader_free(Loader* l);

int loader_request(Loader* l, const Picture* p, TileKey key);

cairo_surface_t* loader_take(Loader* l, TileKey* key);

void loader_cancel_owner(Loader* l, int owner);

#endif
