#ifndef PCB_SCENE_H
#define PCB_SCENE_H

/**
 * @file scene.h
 * @brief Scene composition, layer management and drawing.
 * @ingroup render
 */

#include <cairo.h>

#include "loader.h"
#include "picture.h"
#include "view.h"

/** @brief Image layer and its scene presentation properties. */
typedef struct {
  int id;
  Picture* picture;
  cairo_matrix_t matrix;
  int visible;
  double opacity;
  int selected;
  int perspective;
  double quad[8];
} Layer;

/** @brief Scene state, overview image and ordered detail layers. */
typedef struct {
  char* cache_dir;
  TileCache* cache;
  Loader* loader;
  int fast;
  Picture* overview;
  Layer* layers;
  int layer_count;
  int next_id;
} PcbScene;

/** @brief Create a scene and initialize its rendering resources. 
 * @param[in] cache_dir Tile cache directory.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
PcbScene* scene_create(const char* cache_dir);

/** @brief Release a scene and all resources it owns. 
 * @param[in] s Scene object.
 * @return None.
 */
void scene_free(PcbScene* s);

/** @brief Load an overview image and prepare it for scene insertion. 
 * @param[in] path Input file path.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
Picture* scene_prepare_overview(const char* path);

/** @brief Install a prepared overview in the scene. 
 * @param[in] s Scene object.
 * @param[in] picture Picture to process.
 * @return None.
 */
void scene_commit_overview(PcbScene* s, Picture* picture);

/** @brief Load and set the scene overview in one operation. 
 * @param[in] s Scene object.
 * @param[in] path Input file path.
 * @return Operation status or computed integer value.
 */
int scene_set_overview(PcbScene* s, const char* path);

/** @brief Load and prepare a detail layer using a homography. 
 * @param[in] path Input file path.
 * @param[in] H Receives the height in world coordinates.
 * @param[in] owner Owner identifier used to group or remove tiles.
 * @param[out] out Buffer that receives the generated path.
 * @return Operation status or computed integer value.
 */
int scene_prepare_layer(const char* path, const double H[9], int owner, Layer* out);

/** @brief Prepare a detail layer blended with its overview region. 
 * @param[in] path Input file path.
 * @param[in] overview_path Path to the overview image.
 * @param[in] H Receives the height in world coordinates.
 * @param[in] owner Owner identifier used to group or remove tiles.
 * @param[out] out Buffer that receives the generated path.
 * @return Operation status or computed integer value.
 */
int scene_prepare_layer_blended(const char* path, const char* overview_path, const double H[9], int owner, Layer* out);

/** @brief Insert a prepared layer into the scene. 
 * @param[in] s Scene object.
 * @param[in] prepared Input value used by the operation.
 * @return Operation status or computed integer value.
 */
int scene_commit_layer(PcbScene* s, Layer* prepared);

/** @brief Prepare and insert a detail layer. 
 * @param[in] s Scene object.
 * @param[in] path Input file path.
 * @param[in] H Receives the height in world coordinates.
 * @return Operation status or computed integer value.
 */
int scene_add_layer(PcbScene* s, const char* path, const double H[9]);

/** @brief Remove a layer and release its associated resources. 
 * @param[in] s Scene object.
 * @param[in] id Layer identifier.
 * @return None.
 */
void scene_remove_layer(PcbScene* s, int id);

/** @brief Set a layer visibility flag. 
 * @param[in] s Scene object.
 * @param[in] id Layer identifier.
 * @param[in] visible New layer visibility state.
 * @return None.
 */
void scene_set_layer_visible(PcbScene* s, int id, int visible);

/** @brief Set a layer opacity. 
 * @param[in] s Scene object.
 * @param[in] id Layer identifier.
 * @param[in] alpha Layer opacity in the range 0–1.
 * @return None.
 */
void scene_set_layer_opacity(PcbScene* s, int id, double alpha);

/** @brief Set the selected state of a layer. 
 * @param[in] s Scene object.
 * @param[in] id Layer identifier.
 * @param[in] selected New layer selection state.
 * @return None.
 */
void scene_set_layer_selected(PcbScene* s, int id, int selected);

/** @brief Move a layer to the requested scene position. 
 * @param[in] s Scene object.
 * @param[in] id Layer identifier.
 * @param[in] position Target layer position in the drawing order.
 * @return None.
 */
void scene_set_layer_order(PcbScene* s, int id, int position);

/** @brief Find the topmost layer containing a world-space point. 
 * @param[in] s Scene object.
 * @param[in] wx Receives the world-space X coordinate.
 * @param[in] wy Receives the world-space Y coordinate.
 * @return Identifier of the layer at the given position, or -1.
 */
int scene_layer_at(const PcbScene* s, double wx, double wy);

/** @brief Get the dimensions of the scene in world coordinates. 
 * @param[in] s Scene object.
 * @param[out] w Receives the width in world coordinates.
 * @param[out] h Receives the height in world coordinates.
 * @return None.
 */
void scene_get_world_size(const PcbScene* s, double* w, double* h);

/** @brief Return the memory currently used by the tile cache. 
 * @param[in] s Scene object.
 * @return Current byte count.
 */
long scene_cache_bytes(const PcbScene* s);

/** @brief Enable or disable fast rendering mode. 
 * @param[in] s Scene object.
 * @param[in] fast Whether fast rendering is enabled.
 * @return None.
 */
void scene_set_fast(PcbScene* s, int fast);

/** @brief Set the callback used to request a scene redraw. 
 * @param[in] s Scene object.
 * @param[in] cb Redraw callback.
 * @param[in] user User data passed to the callback.
 * @return None.
 */
void scene_set_redraw_callback(PcbScene* s, void (*cb)(void* user), void* user);

/** @brief Render the visible scene into a Cairo context. 
 * @param[in] s Scene object.
 * @param[in] v View state to update or query.
 * @param[in] cr Input value used by the operation.
 * @param[in] width Receives or specifies the image width in pixels.
 * @param[in] height Receives or specifies the image height in pixels.
 * @return None.
 */
void scene_draw(PcbScene* s, const PcbView* v, cairo_t* cr, int width, int height);

#endif
