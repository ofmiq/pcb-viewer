#ifndef PCB_LOADER_H
#define PCB_LOADER_H

/**
 * @file loader.h
 * @brief Asynchronous tile loading worker.
 * @ingroup render
 */

#include <cairo.h>
#include <pthread.h>

#include "cache.h"
#include "picture.h"

/** @brief Pending tile-loading request. */
typedef struct {
  const Picture* picture;
  TileKey key;
} Job;

/** @brief Completed tile-loading result. */
typedef struct {
  TileKey key;
  cairo_surface_t* surface;
} Done;

/** @brief Worker thread and queues for asynchronous tile loading. */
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

/** @brief Create the background tile loader and start its worker. 
 * @param[in] notify Callback invoked when loading state changes.
 * @param[in] user User data passed to the callback.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
Loader* loader_create(void (*notify)(void* user), void* user);

/** @brief Stop the worker and release the tile loader. 
 * @param[in] l Loader object.
 * @return None.
 */
void loader_free(Loader* l);

/** @brief Queue a tile-loading request. 
 * @param[in] l Loader object.
 * @param[in] p Picture to load or process.
 * @param[in] key Tile key; receives the key of the completed tile when used as output.
 * @return Operation status or computed integer value.
 */
int loader_request(Loader* l, const Picture* p, TileKey key);

/** @brief Take a completed tile from the worker queue. 
 * @param[in] l Loader object.
 * @param[out] key Tile key; receives the key of the completed tile when used as output.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
cairo_surface_t* loader_take(Loader* l, TileKey* key);

/** @brief Cancel queued tile requests belonging to an owner. 
 * @param[in] l Loader object.
 * @param[in] owner Owner identifier used to group or remove tiles.
 * @return None.
 */
void loader_cancel_owner(Loader* l, int owner);

#endif
