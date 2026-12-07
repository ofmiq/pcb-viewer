#include "pcb/loader.h"

#include <pthread.h>
#include <stdlib.h>

typedef struct {
  const Picture* picture;
  TileKey key;
} Job;

typedef struct {
  TileKey key;
  cairo_surface_t* surface;
} Done;

struct Loader {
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
};

static int same_key(TileKey a, TileKey b) {
  return a.owner == b.owner && a.level == b.level && a.tx == b.tx && a.ty == b.ty;
}

static int push_done(Loader* l, TileKey key, cairo_surface_t* surface) {
  if (l->done_count == l->done_capacity) {
    int bigger = l->done_capacity == 0 ? 32 : l->done_capacity * 2;
    Done* done = realloc(l->done, bigger * sizeof(Done));
    if (done == NULL) {
      cairo_surface_destroy(surface);
      return 0;
    }
    l->done = done;
    l->done_capacity = bigger;
  }
  l->done[l->done_count].key = key;
  l->done[l->done_count].surface = surface;
  l->done_count++;
  return 1;
}

static void* worker(void* arg) {
  Loader* l = arg;

  pthread_mutex_lock(&l->lock);
  for (;;) {
    while (!l->quit && l->job_count == 0) {
      pthread_cond_wait(&l->changed, &l->lock);
    }
    if (l->quit) break;

    l->current = l->jobs[--l->job_count];
    l->running = 1;
    pthread_mutex_unlock(&l->lock);

    cairo_surface_t* surface = picture_get_tile(l->current.picture, l->current.key);

    pthread_mutex_lock(&l->lock);
    l->running = 0;
    int delivered = surface != NULL && push_done(l, l->current.key, surface);
    pthread_cond_broadcast(&l->changed);
    if (delivered && l->notify != NULL) {
      pthread_mutex_unlock(&l->lock);
      l->notify(l->user);
      pthread_mutex_lock(&l->lock);
    }
  }
  pthread_mutex_unlock(&l->lock);
  return NULL;
}

Loader* loader_create(void (*notify)(void* user), void* user) {
  Loader* l = calloc(1, sizeof(Loader));
  if (l == NULL) return NULL;

  l->notify = notify;
  l->user = user;
  pthread_mutex_init(&l->lock, NULL);
  pthread_cond_init(&l->changed, NULL);

  if (pthread_create(&l->thread, NULL, worker, l) != 0) {
    pthread_mutex_destroy(&l->lock);
    pthread_cond_destroy(&l->changed);
    free(l);
    return NULL;
  }
  return l;
}

void loader_free(Loader* l) {
  if (l == NULL) return;

  pthread_mutex_lock(&l->lock);
  l->quit = 1;
  pthread_cond_broadcast(&l->changed);
  pthread_mutex_unlock(&l->lock);
  pthread_join(l->thread, NULL);

  for (int i = 0; i < l->done_count; i++) {
    cairo_surface_destroy(l->done[i].surface);
  }
  free(l->jobs);
  free(l->done);
  pthread_mutex_destroy(&l->lock);
  pthread_cond_destroy(&l->changed);
  free(l);
}

int loader_request(Loader* l, const Picture* p, TileKey key) {
  pthread_mutex_lock(&l->lock);

  int known = l->running && same_key(l->current.key, key);
  for (int i = 0; i < l->job_count && !known; i++) {
    known = same_key(l->jobs[i].key, key);
  }

  int added = 0;
  if (!known) {
    if (l->job_count == l->job_capacity) {
      int bigger = l->job_capacity == 0 ? 32 : l->job_capacity * 2;
      Job* jobs = realloc(l->jobs, bigger * sizeof(Job));
      if (jobs != NULL) {
        l->jobs = jobs;
        l->job_capacity = bigger;
      }
    }
    if (l->job_count < l->job_capacity) {
      l->jobs[l->job_count].picture = p;
      l->jobs[l->job_count].key = key;
      l->job_count++;
      added = 1;
      pthread_cond_broadcast(&l->changed);
    }
  }

  pthread_mutex_unlock(&l->lock);
  return added;
}

cairo_surface_t* loader_take(Loader* l, TileKey* key) {
  pthread_mutex_lock(&l->lock);
  cairo_surface_t* surface = NULL;
  if (l->done_count > 0) {
    l->done_count--;
    *key = l->done[l->done_count].key;
    surface = l->done[l->done_count].surface;
  }
  pthread_mutex_unlock(&l->lock);
  return surface;
}

void loader_cancel_owner(Loader* l, int owner) {
  pthread_mutex_lock(&l->lock);

  int kept = 0;
  for (int i = 0; i < l->job_count; i++) {
    if (l->jobs[i].key.owner != owner) l->jobs[kept++] = l->jobs[i];
  }
  l->job_count = kept;

  while (l->running && l->current.key.owner == owner) {
    pthread_cond_wait(&l->changed, &l->lock);
  }

  kept = 0;
  for (int i = 0; i < l->done_count; i++) {
    if (l->done[i].key.owner == owner) {
      cairo_surface_destroy(l->done[i].surface);
    } else {
      l->done[kept++] = l->done[i];
    }
  }
  l->done_count = kept;

  pthread_mutex_unlock(&l->lock);
}
