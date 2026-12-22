/**
 * @file layers.c
 * @brief GTK application and user-interface implementation.
 * @ingroup gui
 */

#include "layers.h"

#include <float.h>
#include <string.h>

#include "canvas.h"
#include "gui_config.h"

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

static void rebuild_list(GuiLayers* layers, int select_index);

static void refresh_list(GuiLayers* layers) { rebuild_list(layers, selected_index(layers)); }

static int scene_position(const GuiLayers* layers, const GuiLayerItem* item) {
  int position = 0;
  for (guint i = 0; i < layers->items->len; ++i) {
    const GuiLayerItem* other = g_ptr_array_index(layers->items, i);
    if (other == item) {
      break;
    }
    if (other->id >= 0) {
      position++;
    }
  }
  return position;
}

static const char* state_text(LayerState state) {
  switch (state) {
    case LAYER_QUEUED:
      return "queued";
    case LAYER_REGISTERING:
      return "registering...";
    case LAYER_FAILED:
      return "failed";
    default:
      return NULL;
  }
}

static void on_visible_toggled(GtkCheckButton* check, gpointer user_data) {
  GuiLayers* layers = g_object_get_data(G_OBJECT(check), "layers");
  GuiLayerItem* layer = user_data;

  layer->visible = gtk_check_button_get_active(check);
  if (layer->id >= 0) {
    scene_set_layer_visible(layers->app->scene, layer->id, layer->visible);
  }
  gui_canvas_queue_redraw(layers->app->canvas);
  gui_layers_request_update(layers);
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

  const char* state = state_text(layer->state);
  char* text =
      state != NULL ? g_strdup_printf("%s (%s)", layer->name, state) : g_strdup(layer->name);
  GtkWidget* label = gtk_label_new(text);
  g_free(text);
  if (layer->state != LAYER_REGISTERED || layer->id < 0) {
    gtk_widget_add_css_class(label, "dim-label");
  }
  gtk_label_set_xalign(GTK_LABEL(label), 0.0);
  gtk_label_set_ellipsize(GTK_LABEL(label), PANGO_ELLIPSIZE_MIDDLE);
  gtk_widget_set_hexpand(label, TRUE);
  char* tip = g_strdup_printf("%s\ninliers %d/%d, RMSE %.2f px (level %d)\n%s", layer->path,
                              layer->result.inliers, layer->result.matches, layer->result.rmse,
                              layer->result.level,
                              layer->id >= 0 ? "loaded in the scene" : "not loaded yet");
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
  for (guint i = 0; i < layers->items->len; ++i) {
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
  if (layer->id >= 0) {
    scene_set_layer_opacity(layers->app->scene, layer->id, layer->opacity);
  }
  gui_canvas_queue_redraw(layers->app->canvas);
}

static void on_row_selected(GtkListBox* list, GtkListBoxRow* row, gpointer user_data) {
  (void)list;
  GuiLayers* layers = user_data;
  int selected = row != NULL ? gtk_list_box_row_get_index(row) : -1;

  for (guint i = 0; i < layers->items->len; ++i) {
    GuiLayerItem* layer = g_ptr_array_index(layers->items, i);
    if (layer->id >= 0) {
      scene_set_layer_selected(layers->app->scene, layer->id, (int)i == selected);
    }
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
  if (layer->id >= 0) {
    scene_remove_layer(layers->app->scene, layer->id);
  }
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
  layers->items->pdata[from] = layers->items->pdata[to];
  layers->items->pdata[to] = layer;
  if (layer->id >= 0) {
    scene_set_layer_order(layers->app->scene, layer->id, scene_position(layers, layer));
  }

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
  layers->opacity_changed_handler = g_signal_connect(layers->opacity_scale, "value-changed",
                                                     G_CALLBACK(on_opacity_changed), layers);
  gtk_box_append(GTK_BOX(opacity), layers->opacity_scale);
  gtk_box_append(GTK_BOX(layers->box), opacity);

  return layers;
}

void gui_layers_free(GuiLayers* layers) {
  if (layers == NULL) {
    return;
  }
  if (layers->update_source != 0) {
    g_source_remove(layers->update_source);
  }
  g_ptr_array_free(layers->items, TRUE);
  g_free(layers);
}

GtkWidget* gui_layers_widget(const GuiLayers* layers) { return layers->box; }

static void compute_quad(GuiLayerItem* item) {
  const double* h = item->result.H;
  const double w = item->result.detail_w;
  const double hh = item->result.detail_h;
  const double corners[4][2] = {{0.0, 0.0}, {w, 0.0}, {w, hh}, {0.0, hh}};

  item->bbox[0] = item->bbox[1] = DBL_MAX;
  item->bbox[2] = item->bbox[3] = -DBL_MAX;
  for (int i = 0; i < 4; ++i) {
    const double x = corners[i][0];
    const double y = corners[i][1];
    const double d = h[6] * x + h[7] * y + h[8];
    const double wx = (h[0] * x + h[1] * y + h[2]) / d;
    const double wy = (h[3] * x + h[4] * y + h[5]) / d;
    item->quad[2 * i] = wx;
    item->quad[2 * i + 1] = wy;
    item->bbox[0] = MIN(item->bbox[0], wx);
    item->bbox[1] = MIN(item->bbox[1], wy);
    item->bbox[2] = MAX(item->bbox[2], wx);
    item->bbox[3] = MAX(item->bbox[3], wy);
  }
}

GuiLayerItem* gui_layers_enqueue(GuiLayers* layers, const char* path) {
  for (guint i = 0; i < layers->items->len; ++i) {
    const GuiLayerItem* other = g_ptr_array_index(layers->items, i);
    if (g_strcmp0(other->path, path) == 0) {
      return NULL;
    }
  }

  GuiLayerItem* layer = g_new0(GuiLayerItem, 1);
  layer->serial = ++layers->next_serial;
  layer->id = -1;
  layer->state = LAYER_QUEUED;
  layer->path = g_strdup(path);
  layer->name = g_path_get_basename(path);
  layer->visible = TRUE;
  layer->opacity = 1.0;
  g_ptr_array_add(layers->items, layer);

  refresh_list(layers);
  return layer;
}

GuiLayerItem* gui_layers_find(const GuiLayers* layers, guint serial) {
  for (guint i = 0; i < layers->items->len; ++i) {
    GuiLayerItem* layer = g_ptr_array_index(layers->items, i);
    if (layer->serial == serial) {
      return layer;
    }
  }
  return NULL;
}

GuiLayerItem* gui_layers_next_queued(const GuiLayers* layers) {
  for (guint i = 0; i < layers->items->len; ++i) {
    GuiLayerItem* layer = g_ptr_array_index(layers->items, i);
    if (layer->state == LAYER_QUEUED) {
      return layer;
    }
  }
  return NULL;
}

void gui_layers_set_registering(GuiLayers* layers, GuiLayerItem* item) {
  item->state = LAYER_REGISTERING;
  refresh_list(layers);
}

void gui_layers_set_registered(GuiLayers* layers, GuiLayerItem* item,
                               const RegistrationResult* result) {
  item->result = *result;
  item->state = LAYER_REGISTERED;
  compute_quad(item);
  refresh_list(layers);
  gui_layers_request_update(layers);
}

void gui_layers_set_failed(GuiLayers* layers, GuiLayerItem* item) {
  item->state = LAYER_FAILED;
  refresh_list(layers);
}

void gui_layers_fail_waiting(GuiLayers* layers) {
  for (guint i = 0; i < layers->items->len; ++i) {
    GuiLayerItem* layer = g_ptr_array_index(layers->items, i);
    if (layer->state == LAYER_QUEUED || layer->state == LAYER_REGISTERING) {
      layer->state = LAYER_FAILED;
    }
  }
  refresh_list(layers);
}

void gui_layers_counts(const GuiLayers* layers, int* registered, int* failed, int* waiting,
                       int* total) {
  *registered = *failed = *waiting = 0;
  *total = (int)layers->items->len;
  for (guint i = 0; i < layers->items->len; ++i) {
    const GuiLayerItem* layer = g_ptr_array_index(layers->items, i);
    if (layer->state == LAYER_REGISTERED) {
      (*registered)++;
    } else if (layer->state == LAYER_FAILED) {
      (*failed)++;
    } else {
      (*waiting)++;
    }
  }
}

static gboolean rects_intersect(const double a[4], const double b[4]) {
  return a[0] < b[2] && a[2] > b[0] && a[1] < b[3] && a[3] > b[1];
}

static void grow_rect(const double rect[4], double margin, double out[4]) {
  const double dx = (rect[2] - rect[0]) * margin;
  const double dy = (rect[3] - rect[1]) * margin;
  out[0] = rect[0] - dx;
  out[1] = rect[1] - dy;
  out[2] = rect[2] + dx;
  out[3] = rect[3] + dy;
}

static double center_distance(const double a[4], const double b[4]) {
  const double dx = (a[0] + a[2]) / 2.0 - (b[0] + b[2]) / 2.0;
  const double dy = (a[1] + a[3]) / 2.0 - (b[1] + b[3]) / 2.0;
  return dx * dx + dy * dy;
}

static int loaded_count(const GuiLayers* layers) {
  int count = 0;
  for (guint i = 0; i < layers->items->len; ++i) {
    const GuiLayerItem* layer = g_ptr_array_index(layers->items, i);
    if (layer->id >= 0) {
      count++;
    }
  }
  return count;
}

static void unload_layer(GuiLayers* layers, GuiLayerItem* item) {
  scene_remove_layer(layers->app->scene, item->id);
  item->id = -1;
  refresh_list(layers);
  gui_canvas_queue_redraw(layers->app->canvas);
}

typedef struct {
  GuiApp* app;
  guint generation, serial;
  char* path;
  char* overview_path;
  double H[9];
  int owner;
  Layer prepared;
  gboolean ok;
} LoadJob;

static void load_job_free(gpointer data) {
  LoadJob* job = data;
  picture_free(job->prepared.picture);
  g_free(job->path);
  g_free(job->overview_path);
  g_free(job);
}

static void load_thread(GTask* task, gpointer source, gpointer data, GCancellable* cancel) {
  (void)source;
  (void)cancel;
  LoadJob* job = data;
  job->ok = scene_prepare_layer_blended(job->path, job->overview_path, job->H, job->owner, &job->prepared);
  g_task_return_boolean(task, job->ok);
}

static void load_done(GObject* source, GAsyncResult* result, gpointer data) {
  (void)source;
  LoadJob* job = data;
  GuiApp* app = job->app;
  g_task_propagate_boolean(G_TASK(result), NULL);
  if (!app->closing && job->generation == app->generation) {
    GuiLayers* layers = app->layers;
    layers->loading = FALSE;
    GuiLayerItem* item = gui_layers_find(layers, job->serial);
    if (item != NULL && item->visible && item->state == LAYER_REGISTERED && item->id < 0) {
      int id = job->ok ? scene_commit_layer(app->scene, &job->prepared) : -1;
      if (id < 0) {
        item->state = LAYER_FAILED;
        gui_app_set_status(app, "Render rejected layer: %s", item->name);
      } else {
        item->id = id;
        scene_set_layer_order(app->scene, id, scene_position(layers, item));
        scene_set_layer_visible(app->scene, id, item->visible);
        scene_set_layer_opacity(app->scene, id, item->opacity);
        scene_set_layer_selected(app->scene, id, selected_layer(layers) == item);
        gui_app_set_status(app, "Loaded %s", item->name);
      }
      refresh_list(layers);
      gui_canvas_queue_redraw(app->canvas);
    }
    gui_layers_request_update(layers);
  }
  app->active_tasks--;
}

static void load_layer(GuiLayers* layers, GuiLayerItem* item) {
  GuiApp* app = layers->app;
  LoadJob* job = g_new0(LoadJob, 1);
  job->app = app;
  job->generation = app->generation;
  job->serial = item->serial;
  job->path = g_strdup(item->path);
  job->overview_path = g_strdup(app->overview_path);
  memcpy(job->H, item->result.H, sizeof(job->H));
  job->owner = app->scene->next_id++;
  layers->loading = TRUE;
  app->active_tasks++;
  gui_app_set_status(app, "Loading %s...", item->name);
  GTask* task = g_task_new(NULL, NULL, load_done, job);
  g_task_set_task_data(task, job, load_job_free);
  g_task_run_in_thread(task, load_thread);
  g_object_unref(task);
}

static GuiLayerItem* pick_candidate(const GuiLayers* layers, const double load_rect[4],
                                    const double viewport[4]) {
  GuiLayerItem* best = NULL;
  double best_distance = DBL_MAX;
  for (guint i = 0; i < layers->items->len; ++i) {
    GuiLayerItem* layer = g_ptr_array_index(layers->items, i);
    if (layer->state != LAYER_REGISTERED || layer->id >= 0 || !layer->visible ||
        !rects_intersect(layer->bbox, load_rect)) {
      continue;
    }
    double distance = center_distance(layer->bbox, viewport);
    if (distance < best_distance) {
      best = layer;
      best_distance = distance;
    }
  }
  return best;
}

static GuiLayerItem* pick_victim(const GuiLayers* layers, const double viewport[4]) {
  GuiLayerItem* worst = NULL;
  double worst_distance = -1.0;
  for (guint i = 0; i < layers->items->len; ++i) {
    GuiLayerItem* layer = g_ptr_array_index(layers->items, i);
    if (layer->id < 0 || rects_intersect(layer->bbox, viewport)) {
      continue;
    }
    double distance = center_distance(layer->bbox, viewport);
    if (distance > worst_distance) {
      worst = layer;
      worst_distance = distance;
    }
  }
  return worst;
}

static void schedule_update(GuiLayers* layers, guint delay_ms);

static gboolean update_tick(gpointer data) {
  GuiLayers* layers = data;
  GuiApp* app = layers->app;
  layers->update_source = 0;

  double viewport[4];
  if (app->closing || layers->loading || app->scene == NULL || !gui_canvas_get_viewport(app->canvas, viewport)) {
    return G_SOURCE_REMOVE;
  }

  double load_rect[4];
  double keep_rect[4];
  grow_rect(viewport, LOAD_MARGIN, load_rect);
  grow_rect(viewport, KEEP_MARGIN, keep_rect);

  for (guint i = 0; i < layers->items->len; ++i) {
    GuiLayerItem* layer = g_ptr_array_index(layers->items, i);
    if (layer->id >= 0 && !rects_intersect(layer->bbox, keep_rect)) {
      unload_layer(layers, layer);
    }
  }

  GuiLayerItem* next = pick_candidate(layers, load_rect, viewport);
  if (next == NULL) {
    layers->announced = 0;
    return G_SOURCE_REMOVE;
  }

  if (loaded_count(layers) >= MAX_LOADED_LAYERS) {
    GuiLayerItem* victim = pick_victim(layers, viewport);
    if (victim == NULL ||
        center_distance(victim->bbox, viewport) <= center_distance(next->bbox, viewport)) {
      return G_SOURCE_REMOVE;
    }
    unload_layer(layers, victim);
  }

  if (layers->announced != next->serial) {
    layers->announced = next->serial;
    gui_app_set_status(app, "Loading %s...", next->name);
    schedule_update(layers, LAZY_STEP_MS);
    return G_SOURCE_REMOVE;
  }

  layers->announced = 0;
  load_layer(layers, next);
  schedule_update(layers, LAZY_STEP_MS);
  return G_SOURCE_REMOVE;
}

static void schedule_update(GuiLayers* layers, guint delay_ms) {
  if (layers->update_source != 0) {
    g_source_remove(layers->update_source);
  }
  layers->update_source = g_timeout_add(delay_ms, update_tick, layers);
}

void gui_layers_request_update(GuiLayers* layers) {
  if (layers != NULL && !layers->app->closing) {
    schedule_update(layers, LAZY_DELAY_MS);
  }
}

void gui_layers_clear(GuiLayers* layers) {
  if (layers == NULL) {
    return;
  }

  if (layers->update_source != 0) {
    g_source_remove(layers->update_source);
    layers->update_source = 0;
  }
  layers->announced = 0;
  for (guint i = 0; i < layers->items->len; ++i) {
    GuiLayerItem* layer = g_ptr_array_index(layers->items, i);
    if (layer->id >= 0) {
      scene_remove_layer(layers->app->scene, layer->id);
    }
  }
  g_ptr_array_set_size(layers->items, 0);
  if (!layers->app->closing) {
    rebuild_list(layers, -1);
  }
}

void gui_layers_select_by_id(GuiLayers* layers, int id) {
  for (guint i = 0; i < layers->items->len && id >= 0; ++i) {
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
