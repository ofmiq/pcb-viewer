#include "register.h"

#include "layers.h"

static GMutex register_lock;

OverviewRef* overview_ref_new(PcbOverview* overview) {
  OverviewRef* ref = g_new0(OverviewRef, 1);
  ref->overview = overview;
  ref->refs = 1;
  return ref;
}

OverviewRef* overview_ref_acquire(OverviewRef* ref) {
  g_atomic_int_inc(&ref->refs);
  return ref;
}

void overview_ref_release(OverviewRef* ref) {
  if (ref != NULL && g_atomic_int_dec_and_test(&ref->refs)) {
    pcb_overview_free(ref->overview);
    g_free(ref);
  }
}

static OverviewRef* ensure_overview(GuiApp* app) {
  if (app->overview != NULL) {
    return app->overview;
  }
  if (app->overview_path == NULL || app->scene == NULL) {
    return NULL;
  }

  PcbOverview* overview = pcb_overview_create(app->overview_path);
  if (overview == NULL) {
    gui_app_set_status(app, "Failed to analyze the overview image");
    return NULL;
  }

  double world_w = 0.0;
  double world_h = 0.0;
  int core_w = 0;
  int core_h = 0;
  scene_get_world_size(app->scene, &world_w, &world_h);
  pcb_overview_get_size(overview, &core_w, &core_h);
  if ((int)world_w != core_w || (int)world_h != core_h) {
    gui_app_set_status(app, "World size mismatch: Render %.0fx%.0f, Core %dx%d", world_w, world_h,
                       core_w, core_h);
    pcb_overview_free(overview);
    return NULL;
  }

  app->overview = overview_ref_new(overview);
  return app->overview;
}

static void register_thread(GTask* task, gpointer source, gpointer task_data,
                            GCancellable* cancellable) {
  (void)source;
  (void)cancellable;

  RegisterJob* job = task_data;

  g_mutex_lock(&register_lock);
  job->status = pcb_register(job->overview->overview, job->path, &job->result);
  g_mutex_unlock(&register_lock);

  g_task_return_boolean(task, TRUE);
}

static void register_job_free(RegisterJob* job) {
  overview_ref_release(job->overview);
  g_free(job->path);
  g_free(job);
}

static void on_register_done(GObject* source, GAsyncResult* result, gpointer user_data) {
  (void)source;

  RegisterJob* job = user_data;

  GuiApp* app = job->app;
  g_task_propagate_boolean(G_TASK(result), NULL);

  app->pending--;
  gui_app_update_busy(app);

  if (!app->closing && job->generation == app->generation) {
    char* name = g_path_get_basename(job->path);
    if (job->status != 0) {
      gui_app_set_status(app, "Failed to register %s (%d matches). Manual alignment is required.",
                         name, job->result.matches);
    } else if (gui_layers_add(app->layers, job->path, &job->result)) {
      gui_app_set_status(app, "%s: inliers %d/%d, RMSE %.2f px", name, job->result.inliers,
                         job->result.matches, job->result.rmse);
    }
    g_free(name);
    if (app->pending > 0) {
      gui_app_set_status(app, "Registrations queued: %d", app->pending);
    }
  }

  register_job_free(job);
}

void gui_register_detail(GuiApp* app, const char* path) {
  OverviewRef* overview = ensure_overview(app);
  if (overview == NULL) {
    return;
  }

  RegisterJob* job = g_new0(RegisterJob, 1);
  job->app = app;
  job->overview = overview_ref_acquire(overview);
  job->path = g_strdup(path);
  job->generation = app->generation;

  app->pending++;
  gui_app_update_busy(app);
  char* name = g_path_get_basename(path);
  gui_app_set_status(app, "Registering: %s...", name);
  g_free(name);

  GTask* task = g_task_new(NULL, NULL, on_register_done, job);
  g_task_set_task_data(task, job, NULL);
  g_task_run_in_thread(task, register_thread);
  g_object_unref(task);
}
