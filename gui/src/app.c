/**
 * @file app.c
 * @brief GTK application and user-interface implementation.
 * @ingroup gui
 */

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

  app->closing = TRUE;
  while (app->active_tasks > 0) {
    g_main_context_iteration(NULL, TRUE);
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

typedef struct {
  GuiApp* app;
  char* path;
  guint request;
  Picture* picture;
} OverviewJob;

static void overview_job_free(gpointer data) {
  OverviewJob* job = data;
  picture_free(job->picture);
  g_free(job->path);
  g_free(job);
}

static void overview_thread(GTask* task, gpointer source, gpointer data, GCancellable* cancel) {
  (void)source;
  (void)cancel;
  OverviewJob* job = data;
  job->picture = scene_prepare_overview(job->path);
  g_task_return_boolean(task, job->picture != NULL);
}

static void overview_done(GObject* source, GAsyncResult* result, gpointer data) {
  (void)source;
  OverviewJob* job = data;
  GuiApp* app = job->app;
  gboolean ok = g_task_propagate_boolean(G_TASK(result), NULL);
  if (!app->closing && job->request == app->overview_request) {
    app->overview_loading = FALSE;
    if (!ok) {
      gui_app_set_status(app, "Failed to load overview image: %s", job->path);
    } else {
      gui_layers_clear(app->layers);
      app->generation++;
      app->layers->loading = FALSE;
      app->register_busy = FALSE;
      app->zoom_pending = FALSE;
      app->pending = 0;
      scene_commit_overview(app->scene, job->picture);
      job->picture = NULL;
      overview_ref_release(app->overview);
      app->overview = NULL;
      g_free(app->overview_path);
      app->overview_path = g_strdup(job->path);
      project_free(app->project);
      app->project = project_open(job->path);
      gui_canvas_reset_view(app->canvas);
      char* name = g_path_get_basename(job->path);
      gui_app_set_status(app, "Overview image: %s", name);
      g_free(name);
    }
    gui_app_update_busy(app);
  }
  app->active_tasks--;
}

gboolean gui_app_load_overview(GuiApp* app, const char* path) {
  if (app == NULL || app->closing || app->scene == NULL || path == NULL) {
    return FALSE;
  }
  OverviewJob* job = g_new0(OverviewJob, 1);
  job->app = app;
  job->path = g_strdup(path);
  job->request = ++app->overview_request;
  app->overview_loading = TRUE;
  app->active_tasks++;
  gui_app_set_status(app, "Loading overview: %s", path);
  gui_app_update_busy(app);
  GTask* task = g_task_new(NULL, NULL, overview_done, job);
  g_task_set_task_data(task, job, overview_job_free);
  g_task_run_in_thread(task, overview_thread);
  g_object_unref(task);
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
    gtk_spinner_set_spinning(GTK_SPINNER(app->spinner), app->pending > 0 || app->overview_loading);
  }
}
