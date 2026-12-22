/**
 * @file register.c
 * @brief GTK application and user-interface implementation.
 * @ingroup gui
 */

#include "register.h"

#include "canvas.h"
#include "layers.h"
#include "project.h"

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

static void register_job_free(RegisterJob* job) {
  overview_ref_release(job->overview);
  g_free(job->overview_path);
  g_free(job->path);
  g_free(job);
}

static void update_pending(GuiApp* app) {
  int registered, failed, waiting, total;
  gui_layers_counts(app->layers, &registered, &failed, &waiting, &total);
  app->pending = waiting;
  gui_app_update_busy(app);
}

static void report_progress(GuiApp* app, const char* last) {
  int registered, failed, waiting, total;
  gui_layers_counts(app->layers, &registered, &failed, &waiting, &total);
  if (waiting > 0) {
    gui_app_set_status(app, "Registered %d/%d%s%s", registered, total, last != NULL ? ", " : "",
                       last != NULL ? last : "");
  } else {
    gui_app_set_status(app, "Registration finished: %d/%d ok, %d failed", registered, total,
                       failed);
  }
}

static void on_item_registered(GuiApp* app, const GuiLayerItem* item) {
  if (app->zoom_pending) {
    app->zoom_pending = FALSE;
    gui_canvas_zoom_to_rect(app->canvas, item->bbox[0], item->bbox[1], item->bbox[2],
                            item->bbox[3]);
  }
}

static void pump(GuiApp* app);

static void register_thread(GTask* task, gpointer source, gpointer task_data,
                            GCancellable* cancellable) {
  (void)source;
  (void)cancellable;

  RegisterJob* job = task_data;
  OverviewRef* ref = job->overview;

  g_mutex_lock(&register_lock);
  if (ref->overview == NULL) {
    ref->overview = pcb_overview_create(job->overview_path);
  }
  if (ref->overview != NULL) {
    job->status = pcb_register(ref->overview, job->path, &job->result);
  } else {
    job->status = -1;
  }
  g_mutex_unlock(&register_lock);

  g_task_return_boolean(task, TRUE);
}

static gboolean verify_overview(GuiApp* app, OverviewRef* ref) {
  if (ref->verified) {
    return TRUE;
  }

  double world_w = 0.0;
  double world_h = 0.0;
  int core_w = 0;
  int core_h = 0;
  scene_get_world_size(app->scene, &world_w, &world_h);
  pcb_overview_get_size(ref->overview, &core_w, &core_h);
  if ((int)world_w != core_w || (int)world_h != core_h) {
    gui_app_set_status(app, "World size mismatch: Render %.0fx%.0f, Core %dx%d", world_w, world_h,
                       core_w, core_h);
    return FALSE;
  }
  ref->verified = TRUE;
  return TRUE;
}

static void handle_result(GuiApp* app, RegisterJob* job) {
  GuiLayerItem* item = gui_layers_find(app->layers, job->serial);
  if (item == NULL) {
    return;
  }

  if (job->overview->overview == NULL) {
    gui_layers_fail_waiting(app->layers);
    gui_app_set_status(app, "Failed to analyze the overview image");
    return;
  }
  if (!verify_overview(app, job->overview)) {
    gui_layers_fail_waiting(app->layers);
    return;
  }

  char* name = g_path_get_basename(job->path);
  if (job->status != 0) {
    gui_layers_set_failed(app->layers, item);
    char* text = g_strdup_printf("%s failed (%d matches)", name, job->result.matches);
    report_progress(app, text);
    g_free(text);
  } else {
    gui_layers_set_registered(app->layers, item, &job->result);
    project_store(app->project, job->path, &job->result);
    on_item_registered(app, item);
    char* text = g_strdup_printf("%s: inliers %d/%d, RMSE %.2f px", name, job->result.inliers,
                                 job->result.matches, job->result.rmse);
    report_progress(app, text);
    g_free(text);
  }
  g_free(name);
}

static void on_register_done(GObject* source, GAsyncResult* result, gpointer user_data) {
  (void)source;

  RegisterJob* job = user_data;
  GuiApp* app = job->app;
  g_task_propagate_boolean(G_TASK(result), NULL);

  if (!app->closing && job->generation == app->generation) {
    app->register_busy = FALSE;
    handle_result(app, job);
    update_pending(app);
    pump(app);
  }
  app->active_tasks--;
  register_job_free(job);
}

static OverviewRef* ensure_overview_ref(GuiApp* app) {
  if (app->overview == NULL) {
    app->overview = overview_ref_new(NULL);
  }
  return app->overview;
}

static void pump(GuiApp* app) {
  if (app->register_busy || app->closing || app->scene == NULL || app->overview_path == NULL) {
    return;
  }
  GuiLayerItem* item = gui_layers_next_queued(app->layers);
  if (item == NULL) {
    return;
  }

  RegisterJob* job = g_new0(RegisterJob, 1);
  job->app = app;
  job->overview = overview_ref_acquire(ensure_overview_ref(app));
  job->overview_path = g_strdup(app->overview_path);
  job->path = g_strdup(item->path);
  job->serial = item->serial;
  job->generation = app->generation;

  gui_layers_set_registering(app->layers, item);
  app->register_busy = TRUE;
  update_pending(app);
  gui_app_set_status(app, "Registering %s...", item->name);

  app->active_tasks++;
  GTask* task = g_task_new(NULL, NULL, on_register_done, job);
  g_task_set_task_data(task, job, NULL);
  g_task_run_in_thread(task, register_thread);
  g_object_unref(task);
}

void gui_register_details(GuiApp* app, char** paths, guint count) {
  if (app->overview_path == NULL || app->scene == NULL) {
    return;
  }

  for (guint i = 0; i < count; ++i) {
    GuiLayerItem* item = gui_layers_enqueue(app->layers, paths[i]);
    if (item == NULL) {
      continue;
    }
    app->zoom_pending = TRUE;
    RegistrationResult cached;
    if (project_lookup(app->project, paths[i], &cached)) {
      gui_layers_set_registered(app->layers, item, &cached);
      on_item_registered(app, item);
    }
  }

  update_pending(app);
  report_progress(app, NULL);
  pump(app);
}
