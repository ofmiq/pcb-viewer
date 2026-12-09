#include "layers.h"

#include "canvas.h"

static void layer_free(gpointer data) {
  GuiLayerItem* layer = data;
  g_free(layer->path);
  g_free(layer->name);
  g_free(layer);
}

static int selected_index(const GuiLayers* layers) {
  GtkListBoxRow* row = gtk_list_box_get_selected_row(GTK_LIST_BOX(layers->list));
  return row != NULL ? gtk_list_box_row_get_index(row) : -1;
}

static GuiLayerItem* selected_layer(const GuiLayers* layers) {
  int index = selected_index(layers);
  if (index < 0 || (guint)index >= layers->items->len) {
    return NULL;
  }
  return g_ptr_array_index(layers->items, index);
}

static void on_visible_toggled(GtkCheckButton* check, gpointer user_data) {
  GuiLayers* layers = g_object_get_data(G_OBJECT(check), "layers");
  GuiLayerItem* layer = user_data;

  layer->visible = gtk_check_button_get_active(check);
  scene_set_layer_visible(layers->app->scene, layer->id, layer->visible);
  gui_canvas_queue_redraw(layers->app->canvas);
}

static GtkWidget* make_row(GuiLayers* layers, GuiLayerItem* layer) {
  GtkWidget* box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
  gtk_widget_set_margin_start(box, 6);
  gtk_widget_set_margin_end(box, 6);
  gtk_widget_set_margin_top(box, 3);
  gtk_widget_set_margin_bottom(box, 3);

  GtkWidget* check = gtk_check_button_new();
  gtk_check_button_set_active(GTK_CHECK_BUTTON(check), layer->visible);
  g_object_set_data(G_OBJECT(check), "layers", layers);
  g_signal_connect(check, "toggled", G_CALLBACK(on_visible_toggled), layer);
  gtk_box_append(GTK_BOX(box), check);

  GtkWidget* label = gtk_label_new(layer->name);
  gtk_label_set_xalign(GTK_LABEL(label), 0.0);
  gtk_label_set_ellipsize(GTK_LABEL(label), PANGO_ELLIPSIZE_MIDDLE);
  gtk_widget_set_hexpand(label, TRUE);
  char* tip = g_strdup_printf("%s\ninliers %d/%d, RMSE %.2f px (level %d)", layer->path,
                              layer->result.inliers, layer->result.matches, layer->result.rmse,
                              layer->result.level);
  gtk_widget_set_tooltip_text(label, tip);
  g_free(tip);
  gtk_box_append(GTK_BOX(box), label);
  return box;
}

static void rebuild_list(GuiLayers* layers, int select_index) {
  GtkWidget* child;
  while ((child = gtk_widget_get_first_child(layers->list)) != NULL) {
    gtk_list_box_remove(GTK_LIST_BOX(layers->list), child);
  }
  for (guint i = 0; i < layers->items->len; i++) {
    GuiLayerItem* layer = g_ptr_array_index(layers->items, i);
    gtk_list_box_append(GTK_LIST_BOX(layers->list), make_row(layers, layer));
  }
  if (select_index >= 0) {
    GtkListBoxRow* row = gtk_list_box_get_row_at_index(GTK_LIST_BOX(layers->list), select_index);
    if (row != NULL) {
      gtk_list_box_select_row(GTK_LIST_BOX(layers->list), row);
    }
  }
}

static void on_opacity_changed(GtkRange* range, gpointer user_data) {
  GuiLayers* layers = user_data;
  GuiLayerItem* layer = selected_layer(layers);
  if (layer == NULL) {
    return;
  }

  layer->opacity = gtk_range_get_value(range);
  scene_set_layer_opacity(layers->app->scene, layer->id, layer->opacity);
  gui_canvas_queue_redraw(layers->app->canvas);
}

static void on_row_selected(GtkListBox* list, GtkListBoxRow* row, gpointer user_data) {
  (void)list;
  GuiLayers* layers = user_data;
  int selected = row != NULL ? gtk_list_box_row_get_index(row) : -1;

  for (guint i = 0; i < layers->items->len; i++) {
    GuiLayerItem* layer = g_ptr_array_index(layers->items, i);
    scene_set_layer_selected(layers->app->scene, layer->id, (int)i == selected);
  }

  GuiLayerItem* layer = selected_layer(layers);
  if (layer != NULL) {
    g_signal_handler_block(layers->opacity_scale, layers->opacity_changed_handler);
    gtk_range_set_value(GTK_RANGE(layers->opacity_scale), layer->opacity);
    g_signal_handler_unblock(layers->opacity_scale, layers->opacity_changed_handler);
  }
  gui_canvas_queue_redraw(layers->app->canvas);
}

static void on_remove_clicked(GtkButton* button, gpointer user_data) {
  (void)button;

  GuiLayers* layers = user_data;
  int index = selected_index(layers);
  if (index < 0) {
    return;
  }

  GuiLayerItem* layer = g_ptr_array_index(layers->items, index);
  scene_remove_layer(layers->app->scene, layer->id);
  g_ptr_array_remove_index(layers->items, index);

  int next = index < (int)layers->items->len ? index : (int)layers->items->len - 1;
  rebuild_list(layers, next);
  gui_canvas_queue_redraw(layers->app->canvas);
}

static void on_move_clicked(GtkButton* button, gpointer user_data) {
  GuiLayers* layers = g_object_get_data(G_OBJECT(button), "layers");
  int direction = GPOINTER_TO_INT(user_data);
  int from = selected_index(layers);
  int to = from + direction;
  if (from < 0 || to < 0 || to >= (int)layers->items->len) {
    return;
  }

  GuiLayerItem* layer = g_ptr_array_index(layers->items, from);
  scene_set_layer_order(layers->app->scene, layer->id, to);
  layers->items->pdata[from] = layers->items->pdata[to];
  layers->items->pdata[to] = layer;

  rebuild_list(layers, to);
  gui_canvas_queue_redraw(layers->app->canvas);
}

static GtkWidget* make_tool_button(GuiLayers* layers, const char* icon, const char* tooltip,
                                   GCallback callback, gpointer data) {
  GtkWidget* button = gtk_button_new_from_icon_name(icon);
  gtk_widget_set_tooltip_text(button, tooltip);
  g_object_set_data(G_OBJECT(button), "layers", layers);
  g_signal_connect(button, "clicked", callback, data);
  return button;
}

GuiLayers* gui_layers_new(GuiApp* app) {
  GuiLayers* layers = g_new0(GuiLayers, 1);
  layers->app = app;
  layers->items = g_ptr_array_new_with_free_func(layer_free);

  layers->box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
  gtk_widget_set_vexpand(layers->box, TRUE);

  GtkWidget* title = gtk_label_new("Layers");
  gtk_label_set_xalign(GTK_LABEL(title), 0.0);
  gtk_widget_set_margin_start(title, 8);
  gtk_box_append(GTK_BOX(layers->box), title);

  GtkWidget* scrolled = gtk_scrolled_window_new();
  gtk_widget_set_vexpand(scrolled, TRUE);
  layers->list = gtk_list_box_new();
  gtk_list_box_set_selection_mode(GTK_LIST_BOX(layers->list), GTK_SELECTION_SINGLE);
  g_signal_connect(layers->list, "row-selected", G_CALLBACK(on_row_selected), layers);
  layers->opacity_changed_handler = g_signal_connect(layers->opacity_scale, "value-changed",
                                                     G_CALLBACK(on_opacity_changed), layers);
  gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scrolled), layers->list);
  gtk_box_append(GTK_BOX(layers->box), scrolled);

  GtkWidget* tools = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 4);
  gtk_widget_set_margin_start(tools, 8);
  gtk_widget_set_margin_end(tools, 8);
  gtk_box_append(GTK_BOX(tools),
                 make_tool_button(layers, "go-up-symbolic", "Move Up", G_CALLBACK(on_move_clicked),
                                  GINT_TO_POINTER(-1)));
  gtk_box_append(GTK_BOX(tools), make_tool_button(layers, "go-down-symbolic", "Move Down",
                                                  G_CALLBACK(on_move_clicked), GINT_TO_POINTER(1)));
  gtk_box_append(GTK_BOX(tools), make_tool_button(layers, "user-trash-symbolic", "Remove Layer",
                                                  G_CALLBACK(on_remove_clicked), layers));
  gtk_box_append(GTK_BOX(layers->box), tools);

  GtkWidget* opacity = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
  gtk_widget_set_margin_start(opacity, 8);
  gtk_widget_set_margin_end(opacity, 8);
  gtk_box_append(GTK_BOX(opacity), gtk_label_new("Opacity"));
  layers->opacity_scale = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0.0, 1.0, 0.05);
  gtk_scale_set_draw_value(GTK_SCALE(layers->opacity_scale), FALSE);
  gtk_range_set_value(GTK_RANGE(layers->opacity_scale), 1.0);
  gtk_widget_set_hexpand(layers->opacity_scale, TRUE);
  g_signal_connect(layers->opacity_scale, "value-changed", G_CALLBACK(on_opacity_changed), layers);
  gtk_box_append(GTK_BOX(opacity), layers->opacity_scale);
  gtk_box_append(GTK_BOX(layers->box), opacity);

  return layers;
}

void gui_layers_free(GuiLayers* layers) {
  if (layers == NULL) {
    return;
  }
  g_ptr_array_free(layers->items, TRUE);
  g_free(layers);
}

GtkWidget* gui_layers_widget(const GuiLayers* layers) { return layers->box; }

gboolean gui_layers_add(GuiLayers* layers, const char* path, const RegistrationResult* result) {
  GuiApp* app = layers->app;

  int id = scene_add_layer(app->scene, path, result->H);
  if (id < 0) {
    gui_app_set_status(app, "Render rejected layer: %s", path);
    return FALSE;
  }

  GuiLayerItem* layer = g_new0(GuiLayerItem, 1);
  layer->id = id;
  layer->path = g_strdup(path);
  layer->name = g_path_get_basename(path);
  layer->result = *result;
  layer->visible = TRUE;
  layer->opacity = 1.0;
  g_ptr_array_add(layers->items, layer);

  rebuild_list(layers, (int)layers->items->len - 1);
  gui_canvas_queue_redraw(app->canvas);
  return TRUE;
}

void gui_layers_clear(GuiLayers* layers) {
  if (layers == NULL) {
    return;
  }

  for (guint i = 0; i < layers->items->len; i++) {
    GuiLayerItem* layer = g_ptr_array_index(layers->items, i);
    scene_remove_layer(layers->app->scene, layer->id);
  }
  g_ptr_array_set_size(layers->items, 0);
  if (!layers->app->closing) {
    rebuild_list(layers, -1);
  }
}

void gui_layers_select_by_id(GuiLayers* layers, int id) {
  for (guint i = 0; i < layers->items->len; i++) {
    GuiLayerItem* layer = g_ptr_array_index(layers->items, i);
    if (layer->id == id) {
      GtkListBoxRow* row = gtk_list_box_get_row_at_index(GTK_LIST_BOX(layers->list), (int)i);
      if (row != NULL) {
        gtk_list_box_select_row(GTK_LIST_BOX(layers->list), row);
      }
      return;
    }
  }
  gtk_list_box_unselect_all(GTK_LIST_BOX(layers->list));
}
