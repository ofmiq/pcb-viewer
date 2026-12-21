#include "app.h"

#include <stdarg.h>

#include "canvas.h"
#include "files.h"
#include "gui_config.h"
#include "layers.h"
#include "project.h"
#include "register.h"

static gboolean redraw_idle(gpointer data) {
  GuiApp* app = data;
  g_atomic_int_set(&app->redraw_pending, 0);
  if (!app->closing) {
    gui_canvas_queue_redraw(app->canvas);
  }
  return G_SOURCE_REMOVE;
}

static void on_scene_changed(void* user) {
  GuiApp* app = user;
  if (g_atomic_int_compare_and_exchange(&app->redraw_pending, 0, 1)) {
    g_idle_add(redraw_idle, app);
  }
}

GuiApp* gui_app_new(void) {
  GuiApp* app = g_new0(GuiApp, 1);

  char* cache_dir = NULL;
#if USE_DISK_CACHE
  cache_dir = g_build_filename(g_get_user_cache_dir(), CACHE_SUBDIR, NULL);
#endif
  app->scene = scene_create(cache_dir);
  g_free(cache_dir);
  if (app->scene != NULL) {
    scene_set_redraw_callback(app->scene, on_scene_changed, app);
  }
  return app;
}

void gui_app_free(GuiApp* app) {
  if (app == NULL) {
    return;
  }

  if (app->scene != NULL) {
    scene_free(app->scene);
  }
  gui_layers_free(app->layers);
  gui_files_free(app->files);
  gui_canvas_free(app->canvas);
  overview_ref_release(app->overview);
  project_free(app->project);
  g_free(app->overview_path);
  g_free(app);
}

gboolean gui_app_load_overview(GuiApp* app, const char* path) {
  if (app->scene == NULL || scene_set_overview(app->scene, path) != 0) {
    gui_app_set_status(app, "Failed to load overview image: %s", path);
    return FALSE;
  }

  gui_layers_clear(app->layers);
  app->generation++;
  app->register_busy = FALSE;
  app->zoom_pending = FALSE;
  app->pending = 0;
  gui_app_update_busy(app);
  overview_ref_release(app->overview);
  app->overview = NULL;
  g_free(app->overview_path);
  app->overview_path = g_strdup(path);
  project_free(app->project);
  app->project = project_open(path);

  gui_canvas_reset_view(app->canvas);

  char* name = g_path_get_basename(path);
  gui_app_set_status(app, "Overview image: %s", name);
  g_free(name);
  return TRUE;
}

void gui_app_set_status(GuiApp* app, const char* format, ...) {
  va_list args;
  va_start(args, format);
  char* text = g_strdup_vprintf(format, args);
  va_end(args);

  if (app->status_label != NULL && !app->closing) {
    gtk_label_set_text(GTK_LABEL(app->status_label), text);
  }
  g_printerr("%s\n", text);
  g_free(text);
}

void gui_app_update_busy(GuiApp* app) {
  if (app->spinner != NULL && !app->closing) {
    gtk_spinner_set_spinning(GTK_SPINNER(app->spinner), app->pending > 0);
  }
}
