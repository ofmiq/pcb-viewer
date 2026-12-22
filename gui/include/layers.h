#ifndef LAYERS_H
#define LAYERS_H

/**
 * @file layers.h
 * @brief GUI layer list and registration state management.
 * @ingroup gui
 */

#include "app.h"
#include "registration.h"

/** @brief Registration state of a detail image. */
typedef enum { LAYER_QUEUED, LAYER_REGISTERING, LAYER_REGISTERED, LAYER_FAILED } LayerState;

/** @brief A detail image and its registration/UI state. */
typedef struct {
  guint serial;
  int id;
  LayerState state;
  char* path;
  char* name;
  RegistrationResult result;
  double quad[8];
  double bbox[4];
  gboolean visible;
  double opacity;
} GuiLayerItem;

struct GuiLayers {
  GuiApp* app;
  GtkWidget* box;
  GtkWidget* list;
  GtkWidget* opacity_scale;
  gulong opacity_changed_handler;
  GPtrArray* items;
  guint next_serial;
  guint update_source;
  guint announced;
  gboolean loading;
};

/** @brief Create the layer panel. 
 * @param[in] app Application state.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
GuiLayers* gui_layers_new(GuiApp* app);

/** @brief Release the layer panel and its items. 
 * @param[in] layers Layer-list object.
 * @return None.
 */
void gui_layers_free(GuiLayers* layers);

/** @brief Return the GTK widget owned by the layer panel. 
 * @param[in] layers Layer-list object.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
GtkWidget* gui_layers_widget(const GuiLayers* layers);

/** @brief Add a detail image to the registration queue. 
 * @param[in] layers Layer-list object.
 * @param[in] path Input file path.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
GuiLayerItem* gui_layers_enqueue(GuiLayers* layers, const char* path);

/** @brief Find a queued layer by its serial number. 
 * @param[in] layers Layer-list object.
 * @param[in] serial Layer request serial number.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
GuiLayerItem* gui_layers_find(const GuiLayers* layers, guint serial);

/** @brief Get the next layer waiting for registration. 
 * @param[in] layers Layer-list object.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
GuiLayerItem* gui_layers_next_queued(const GuiLayers* layers);

/** @brief Mark a layer as currently registering. 
 * @param[in] layers Layer-list object.
 * @param[in] item Input value used by the operation.
 * @return None.
 */
void gui_layers_set_registering(GuiLayers* layers, GuiLayerItem* item);

/** @brief Store registration results and mark a layer registered. 
 * @param[in] layers Layer-list object.
 * @param[in] item Input value used by the operation.
 * @param[in] result Receives or identifies the operation result.
 * @return None.
 */
void gui_layers_set_registered(GuiLayers* layers, GuiLayerItem* item,
                               const RegistrationResult* result);

/** @brief Mark a layer registration as failed. 
 * @param[in] layers Layer-list object.
 * @param[in] item Input value used by the operation.
 * @return None.
 */
void gui_layers_set_failed(GuiLayers* layers, GuiLayerItem* item);

/** @brief Mark all waiting layers as failed. 
 * @param[in] layers Layer-list object.
 * @return None.
 */
void gui_layers_fail_waiting(GuiLayers* layers);

/** @brief Get counts of layers grouped by registration state. 
 * @param[in] layers Layer-list object.
 * @param[out] registered Receives the number of registered layers.
 * @param[out] failed Receives the number of failed layers.
 * @param[out] waiting Receives the number of waiting layers.
 * @param[out] total Receives the total number of layers.
 * @return None.
 */
void gui_layers_counts(const GuiLayers* layers, int* registered, int* failed, int* waiting,
                       int* total);

/** @brief Schedule a layer-panel update. 
 * @param[in] layers Layer-list object.
 * @return None.
 */
void gui_layers_request_update(GuiLayers* layers);

/** @brief Remove all items from the layer panel. 
 * @param[in] layers Layer-list object.
 * @return None.
 */
void gui_layers_clear(GuiLayers* layers);

/** @brief Select a layer by its scene identifier. 
 * @param[in] layers Layer-list object.
 * @param[in] id Layer identifier.
 * @return None.
 */
void gui_layers_select_by_id(GuiLayers* layers, int id);

#endif  // LAYERS_H
