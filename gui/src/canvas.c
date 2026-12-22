/**
 * @file canvas.c
 * @brief GTK application and user-interface implementation.
 * @ingroup gui
 */

#include "canvas.h"

#include "gui_config.h"
#include "layers.h"
#include "view.h"

static gboolean end_fast_mode(gpointer data) {
  GuiCanvas* canvas = data;
  canvas->fast_timeout = 0;
  if (canvas->app->scene != NULL) {
    scene_set_fast(canvas->app->scene, 0);
  }
  gui_canvas_queue_redraw(canvas);
  return G_SOURCE_REMOVE;
}

static void begin_fast_mode(GuiCanvas* canvas) {
  if (canvas->app->scene == NULL) {
    return;
  }
  scene_set_fast(canvas->app->scene, 1);
  if (canvas->fast_timeout != 0) {
    g_source_remove(canvas->fast_timeout);
  }
  canvas->fast_timeout = g_timeout_add(FAST_MODE_MS, end_fast_mode, canvas);
}

static gboolean get_world_size(const GuiCanvas* canvas, double* width, double* height) {
  *width = 0.0;
  *height = 0.0;
  if (canvas->app->scene == NULL) {
    return FALSE;
  }
  scene_get_world_size(canvas->app->scene, width, height);
  return *width > 0.0 && *height > 0.0;
}

static void apply_target(GuiCanvas* canvas, double world_w, double world_h, int width, int height) {
  const double rect_w = canvas->target[2] - canvas->target[0];
  const double rect_h = canvas->target[3] - canvas->target[1];
  if (rect_w <= 0.0 || rect_h <= 0.0) {
    return;
  }

  double min_zoom = MIN((double)width / world_w, (double)height / world_h);
  double scale = FIRST_DETAIL_FILL * MIN(width / rect_w, height / rect_h);
  canvas->view.scale = CLAMP(scale, min_zoom, MAX_ZOOM);

  double center_x = (canvas->target[0] + canvas->target[2]) / 2.0;
  double center_y = (canvas->target[1] + canvas->target[3]) / 2.0;
  double now_x, now_y;
  view_screen_to_world(&canvas->view, width / 2.0, height / 2.0, &now_x, &now_y);
  view_pan(&canvas->view, (now_x - center_x) * canvas->view.scale,
           (now_y - center_y) * canvas->view.scale);
}

static void on_draw(GtkDrawingArea* area, cairo_t* cr, int width, int height, gpointer user_data) {
  (void)area;

  GuiCanvas* canvas = user_data;
  double world_w, world_h;
  if (!get_world_size(canvas, &world_w, &world_h)) {
    return;
  }

  if (!canvas->fitted) {
    view_fit(&canvas->view, world_w, world_h, width, height);
    canvas->fitted = TRUE;
  }
  if (canvas->has_target) {
    apply_target(canvas, world_w, world_h, width, height);
    canvas->has_target = FALSE;
  }
  view_clamp(&canvas->view, world_w, world_h, width, height);
  scene_draw(canvas->app->scene, &canvas->view, cr, width, height);

  gui_layers_request_update(canvas->app->layers);
}

static void on_motion(GtkEventControllerMotion* controller, double x, double y,
                      gpointer user_data) {
  (void)controller;
  GuiCanvas* canvas = user_data;
  canvas->mouse_x = x;
  canvas->mouse_y = y;
}

static gboolean on_scroll(GtkEventControllerScroll* controller, double dx, double dy,
                          gpointer user_data) {
  (void)controller;
  (void)dx;

  GuiCanvas* canvas = user_data;
  double world_w, world_h;
  if (!get_world_size(canvas, &world_w, &world_h)) {
    return TRUE;
  }

  int width = gtk_widget_get_width(canvas->area);
  int height = gtk_widget_get_height(canvas->area);
  double fit_x = (double)width / world_w;
  double fit_y = (double)height / world_h;
  double min_zoom = fit_x < fit_y ? fit_x : fit_y;

  double factor = dy < 0 ? ZOOM_STEP : 1.0 / ZOOM_STEP;
  if (canvas->view.scale * factor < min_zoom) {
    factor = min_zoom / canvas->view.scale;
  } else if (canvas->view.scale * factor > MAX_ZOOM) {
    factor = MAX_ZOOM / canvas->view.scale;
  }

  begin_fast_mode(canvas);
  view_zoom_at(&canvas->view, canvas->mouse_x, canvas->mouse_y, factor);
  view_clamp(&canvas->view, world_w, world_h, width, height);
  gtk_widget_queue_draw(canvas->area);
  return TRUE;
}

static void on_drag_begin(GtkGestureDrag* gesture, double x, double y, gpointer user_data) {
  (void)gesture;
  (void)x;
  (void)y;

  GuiCanvas* canvas = user_data;
  canvas->last_drag_x = 0.0;
  canvas->last_drag_y = 0.0;
}

static void on_drag_update(GtkGestureDrag* gesture, double offset_x, double offset_y,
                           gpointer user_data) {
  (void)gesture;

  GuiCanvas* canvas = user_data;
  double world_w, world_h;
  if (!get_world_size(canvas, &world_w, &world_h)) {
    return;
  }

  begin_fast_mode(canvas);
  view_pan(&canvas->view, offset_x - canvas->last_drag_x, offset_y - canvas->last_drag_y);
  canvas->last_drag_x = offset_x;
  canvas->last_drag_y = offset_y;

  view_clamp(&canvas->view, world_w, world_h, gtk_widget_get_width(canvas->area),
             gtk_widget_get_height(canvas->area));
  gtk_widget_queue_draw(canvas->area);
}

static void on_right_click(GtkGestureClick* gesture, int n_press, double x, double y,
                           gpointer user_data) {
  (void)gesture;
  (void)n_press;

  GuiCanvas* canvas = user_data;
  if (canvas->app->scene == NULL) {
    return;
  }

  double world_x, world_y;
  view_screen_to_world(&canvas->view, x, y, &world_x, &world_y);
  int id = scene_layer_at(canvas->app->scene, world_x, world_y);
  gui_layers_select_by_id(canvas->app->layers, id);
}

static void on_area_destroy(GtkWidget* widget, gpointer user_data) {
  (void)widget;

  GuiCanvas* canvas = user_data;
  canvas->area = NULL;
}

GuiCanvas* gui_canvas_new(GuiApp* app) {
  GuiCanvas* canvas = g_new0(GuiCanvas, 1);
  canvas->app = app;
  canvas->view.scale = 1.0;

  canvas->area = gtk_drawing_area_new();
  gtk_widget_set_hexpand(canvas->area, TRUE);
  gtk_widget_set_vexpand(canvas->area, TRUE);
  gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(canvas->area), on_draw, canvas, NULL);
  g_signal_connect(canvas->area, "destroy", G_CALLBACK(on_area_destroy), canvas);

  GtkEventController* motion = gtk_event_controller_motion_new();
  g_signal_connect(motion, "motion", G_CALLBACK(on_motion), canvas);
  gtk_widget_add_controller(canvas->area, motion);

  GtkEventController* scroll =
      gtk_event_controller_scroll_new(GTK_EVENT_CONTROLLER_SCROLL_VERTICAL);
  g_signal_connect(scroll, "scroll", G_CALLBACK(on_scroll), canvas);
  gtk_widget_add_controller(canvas->area, scroll);

  GtkGesture* drag = gtk_gesture_drag_new();
  gtk_gesture_single_set_button(GTK_GESTURE_SINGLE(drag), GDK_BUTTON_PRIMARY);
  g_signal_connect(drag, "drag-begin", G_CALLBACK(on_drag_begin), canvas);
  g_signal_connect(drag, "drag-update", G_CALLBACK(on_drag_update), canvas);
  gtk_widget_add_controller(canvas->area, GTK_EVENT_CONTROLLER(drag));

  GtkGesture* click = gtk_gesture_click_new();
  gtk_gesture_single_set_button(GTK_GESTURE_SINGLE(click), GDK_BUTTON_SECONDARY);
  g_signal_connect(click, "pressed", G_CALLBACK(on_right_click), canvas);
  gtk_widget_add_controller(canvas->area, GTK_EVENT_CONTROLLER(click));

  return canvas;
}

void gui_canvas_free(GuiCanvas* canvas) {
  if (canvas == NULL) {
    return;
  }
  if (canvas->fast_timeout != 0) {
    g_source_remove(canvas->fast_timeout);
  }
  g_free(canvas);
}

GtkWidget* gui_canvas_widget(const GuiCanvas* canvas) { return canvas->area; }

void gui_canvas_queue_redraw(GuiCanvas* canvas) {
  if (canvas != NULL && canvas->area != NULL) {
    gtk_widget_queue_draw(canvas->area);
  }
}

void gui_canvas_reset_view(GuiCanvas* canvas) {
  if (canvas == NULL) {
    return;
  }
  canvas->fitted = FALSE;
  canvas->has_target = FALSE;
  gui_canvas_queue_redraw(canvas);
}

void gui_canvas_zoom_to_rect(GuiCanvas* canvas, double x0, double y0, double x1, double y1) {
  if (canvas == NULL) {
    return;
  }
  canvas->target[0] = x0;
  canvas->target[1] = y0;
  canvas->target[2] = x1;
  canvas->target[3] = y1;
  canvas->has_target = TRUE;
  canvas->fitted = TRUE;
  gui_canvas_queue_redraw(canvas);
}

gboolean gui_canvas_get_viewport(const GuiCanvas* canvas, double out[4]) {
  if (canvas == NULL || canvas->area == NULL || !canvas->fitted) {
    return FALSE;
  }
  int width = gtk_widget_get_width(canvas->area);
  int height = gtk_widget_get_height(canvas->area);
  if (width <= 0 || height <= 0) {
    return FALSE;
  }

  double x0, y0, x1, y1;
  view_screen_to_world(&canvas->view, 0.0, 0.0, &x0, &y0);
  view_screen_to_world(&canvas->view, width, height, &x1, &y1);
  out[0] = MIN(x0, x1);
  out[1] = MIN(y0, y1);
  out[2] = MAX(x0, x1);
  out[3] = MAX(y0, y1);
  return TRUE;
}
