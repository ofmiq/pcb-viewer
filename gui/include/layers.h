#ifndef LAYERS_H
#define LAYERS_H

#include "app.h"
#include "registration.h"

typedef struct {
  int id;
  char* path;
  char* name;
  RegistrationResult result;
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
};

GuiLayers* gui_layers_new(GuiApp* app);
void gui_layers_free(GuiLayers* layers);
GtkWidget* gui_layers_widget(const GuiLayers* layers);

gboolean gui_layers_add(GuiLayers* layers, const char* path, const RegistrationResult* result);

void gui_layers_clear(GuiLayers* layers);
void gui_layers_select_by_id(GuiLayers* layers, int id);

#endif  // LAYERS_H
