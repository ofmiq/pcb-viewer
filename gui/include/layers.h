#ifndef LAYERS_H
#define LAYERS_H

#include "app.h"
#include "registration.h"

typedef enum { LAYER_QUEUED, LAYER_REGISTERING, LAYER_REGISTERED, LAYER_FAILED } LayerState;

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

GuiLayers* gui_layers_new(GuiApp* app);
void gui_layers_free(GuiLayers* layers);
GtkWidget* gui_layers_widget(const GuiLayers* layers);

GuiLayerItem* gui_layers_enqueue(GuiLayers* layers, const char* path);
GuiLayerItem* gui_layers_find(const GuiLayers* layers, guint serial);
GuiLayerItem* gui_layers_next_queued(const GuiLayers* layers);
void gui_layers_set_registering(GuiLayers* layers, GuiLayerItem* item);
void gui_layers_set_registered(GuiLayers* layers, GuiLayerItem* item,
                               const RegistrationResult* result);
void gui_layers_set_failed(GuiLayers* layers, GuiLayerItem* item);
void gui_layers_fail_waiting(GuiLayers* layers);
void gui_layers_counts(const GuiLayers* layers, int* registered, int* failed, int* waiting,
                       int* total);

void gui_layers_request_update(GuiLayers* layers);

void gui_layers_clear(GuiLayers* layers);
void gui_layers_select_by_id(GuiLayers* layers, int id);

#endif  // LAYERS_H
