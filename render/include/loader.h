#ifndef PCB_LOADER_H
#define PCB_LOADER_H

#include <cairo.h>
#include <pthread.h>

#include "cache.h"
#include "picture.h"

typedef struct {
  const Picture* picture;
  TileKey key;
} Job;

typedef struct {
  TileKey key;
  cairo_surface_t* surface;
} Done;

typedef struct {
  pthread_t thread;
  pthread_mutex_t lock;
  pthread_cond_t changed;
  void (*notify)(void* user);
  void* user;

  Job* jobs;
  int job_count;
  int job_capacity;

  Done* done;
  int done_count;
  int done_capacity;

  int running;
  Job current;
  int quit;
} Loader;

Loader* loader_create(void (*notify)(void* user), void* user);
void loader_free(Loader* l);

int loader_request(Loader* l, const Picture* p, TileKey key);

cairo_surface_t* loader_take(Loader* l, TileKey* key);

void loader_cancel_owner(Loader* l, int owner);

#endif
