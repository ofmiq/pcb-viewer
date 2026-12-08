#include "gui.h"
#include "pcb/scene.h"
#include "pcb/view.h"

static GtkWidget *window = NULL;
static GtkWidget *drawing_area = NULL;
static GtkWidget *file_list_box = NULL;
static char *current_folder_path = NULL;

static PcbScene *scene = NULL;
static PcbView view = {1.0, 0.0, 0.0};
static gboolean is_view_fitted = FALSE;

static double cur_mouse_x = 0.0;
static double cur_mouse_y = 0.0;
static double last_drag_x = 0.0;
static double last_drag_y = 0.0;

static void load_image_from_path (const char *path) {
  if (!scene) {
    scene = scene_create ();
  }

  if (scene_set_overview (scene, path) != 0) {
    g_printerr ("Failed to load overview image: %s\n", path);
    return;
  }

  is_view_fitted = FALSE;

  if (drawing_area) {
    gtk_widget_queue_draw (drawing_area);
  }
}

static void on_file_dialog_done (GObject *source_object, GAsyncResult *res, gpointer user_data) {
  GtkFileDialog *dialog = GTK_FILE_DIALOG (source_object);
  GFile *file = gtk_file_dialog_open_finish (dialog, res, NULL);

  if (file) {
    char *path = g_file_get_path (file);
    if (path) {
      load_image_from_path (path);
      g_free (path);
    }
    g_object_unref (file);
  }
}

static void on_open_file_clicked (GtkButton *btn, gpointer user_data) {
  GtkFileDialog *dialog = gtk_file_dialog_new ();
  gtk_file_dialog_set_title (dialog, "Відкрити зображення плати");

  GtkFileFilter *filter = gtk_file_filter_new ();
  gtk_file_filter_set_name (filter, "Зображення (*.png, *.jpg)");
  gtk_file_filter_add_mime_type (filter, "image/png");
  gtk_file_filter_add_mime_type (filter, "image/jpeg");

  GListStore *filters = g_list_store_new (GTK_TYPE_FILE_FILTER);
  g_list_store_append (filters, filter);
  gtk_file_dialog_set_filters (dialog, G_LIST_MODEL (filters));

  gtk_file_dialog_open (dialog, GTK_WINDOW (window), NULL, on_file_dialog_done, NULL);

  g_object_unref (filter);
  g_object_unref (filters);
  g_object_unref (dialog);
}

static void on_file_row_activated (GtkListBox *box, GtkListBoxRow *row, gpointer user_data) {
  if (!row || !current_folder_path) return;

  GtkWidget *label = gtk_list_box_row_get_child (row);
  const char *filename = gtk_label_get_text (GTK_LABEL (label));
  char *full_path = g_build_filename (current_folder_path, filename, NULL);

  load_image_from_path (full_path);
  g_free (full_path);
}

static void populate_file_list (const char *folder_path) {
  if (!file_list_box) return;

  GtkWidget *child;
  while ((child = gtk_widget_get_first_child (file_list_box)) != NULL) {
    gtk_list_box_remove (GTK_LIST_BOX (file_list_box), child);
  }

  g_free (current_folder_path);
  current_folder_path = g_strdup (folder_path);

  GDir *dir = g_dir_open (folder_path, 0, NULL);
  if (!dir) return;

  const char *name;
  while ((name = g_dir_read_name (dir)) != NULL) {
    if (g_str_has_suffix (name, ".png") || g_str_has_suffix (name, ".PNG") ||
        g_str_has_suffix (name, ".jpg") || g_str_has_suffix (name, ".JPG") ||
        g_str_has_suffix (name, ".jpeg") || g_str_has_suffix (name, ".JPEG")) {
      GtkWidget *lbl = gtk_label_new (name);
      gtk_label_set_xalign (GTK_LABEL (lbl), 0.0);
      gtk_widget_set_margin_start (lbl, 8);
      gtk_widget_set_margin_end (lbl, 8);
      gtk_widget_set_margin_top (lbl, 4);
      gtk_widget_set_margin_bottom (lbl, 4);
      gtk_list_box_append (GTK_LIST_BOX (file_list_box), lbl);
    }
  }
  g_dir_close (dir);
}

static void on_folder_dialog_done (GObject *source_object, GAsyncResult *res, gpointer user_data) {
  GtkFileDialog *dialog = GTK_FILE_DIALOG (source_object);
  GFile *folder = gtk_file_dialog_select_folder_finish (dialog, res, NULL);

  if (folder) {
    char *folder_path = g_file_get_path (folder);
    if (folder_path) {
      populate_file_list (folder_path);
      g_free (folder_path);
    }
    g_object_unref (folder);
  }
}

static void on_open_folder_clicked (GtkButton *btn, gpointer user_data) {
  GtkFileDialog *dialog = gtk_file_dialog_new ();
  gtk_file_dialog_set_title (dialog, "Вибрати папку з проєктом / платами");

  gtk_file_dialog_select_folder (dialog, GTK_WINDOW (window), NULL, on_folder_dialog_done, NULL);
  g_object_unref (dialog);
}

static void on_draw (GtkDrawingArea *area, cairo_t *cr, int width, int height, gpointer user_data) {
  if (!scene) return;

  double world_w = 0.0, world_h = 0.0;
  scene_get_world_size (scene, &world_w, &world_h);
  if (world_w <= 0.0 || world_h <= 0.0) return;

  if (!is_view_fitted) {
    view_fit (&view, world_w, world_h, width, height);
    is_view_fitted = TRUE;
  }

  view_clamp (&view, world_w, world_h, width, height);
  scene_draw (scene, &view, cr, width, height);
}

static void on_motion (GtkEventControllerMotion *ctrl, double x, double y, gpointer user_data) {
  cur_mouse_x = x;
  cur_mouse_y = y;
}

static gboolean on_scroll (GtkEventControllerScroll *ctrl, double dx, double dy, gpointer user_data) {
  if (!scene) return TRUE;

  GtkWidget *widget = GTK_WIDGET (user_data);
  int w = gtk_widget_get_width (widget);
  int h = gtk_widget_get_height (widget);

  double world_w = 0.0, world_h = 0.0;
  scene_get_world_size (scene, &world_w, &world_h);
  if (world_w <= 0.0 || world_h <= 0.0) return TRUE;

  double fit_x = (double)w / world_w;
  double fit_y = (double)h / world_h;
  double min_zoom = (fit_x < fit_y) ? fit_x : fit_y;

  double factor = (dy < 0) ? 1.15 : (1.0 / 1.15);
  if (view.scale * factor < min_zoom) {
    factor = min_zoom / view.scale;
  } else if (view.scale * factor > 15.0) {
    factor = 15.0 / view.scale;
  }

  view_zoom_at (&view, cur_mouse_x, cur_mouse_y, factor);
  view_clamp (&view, world_w, world_h, w, h);

  gtk_widget_queue_draw (widget);
  return TRUE;
}

static void on_pan_begin (GtkGestureDrag *gesture, double x, double y, gpointer user_data) {
  last_drag_x = 0.0;
  last_drag_y = 0.0;
}

static void on_pan_update (GtkGestureDrag *gesture, double offset_x, double offset_y, gpointer user_data) {
  if (!scene) return;

  GtkWidget *widget = GTK_WIDGET (user_data);
  double dx = offset_x - last_drag_x;
  double dy = offset_y - last_drag_y;
  last_drag_x = offset_x;
  last_drag_y = offset_y;

  view_pan (&view, dx, dy);

  double world_w = 0.0, world_h = 0.0;
  scene_get_world_size (scene, &world_w, &world_h);
  view_clamp (&view, world_w, world_h, gtk_widget_get_width (widget), gtk_widget_get_height (widget));

  gtk_widget_queue_draw (widget);
}

static void on_window_destroy (GtkWidget *widget, gpointer user_data) {
  g_clear_pointer (&scene, scene_free);
  g_clear_pointer (&current_folder_path, g_free);
  drawing_area = NULL;
  file_list_box = NULL;
  is_view_fitted = FALSE;
}

static GtkWidget *do_image (GtkApplication* app) {
  if (!window) {
    window = gtk_application_window_new (app);

    gtk_window_set_title (GTK_WINDOW (window), "PCB Viewer");
    gtk_window_set_default_size (GTK_WINDOW (window), 1000, 700);
    g_object_add_weak_pointer (G_OBJECT (window), (gpointer*)&window);
    g_signal_connect (window, "destroy", G_CALLBACK (on_window_destroy), NULL);

    GtkWidget *header = gtk_header_bar_new ();
    gtk_window_set_titlebar (GTK_WINDOW (window), header);

    GtkWidget *btn_open_file = gtk_button_new_from_icon_name ("image-x-generic-symbolic");
    gtk_widget_set_tooltip_text (btn_open_file, "Open file (PNG/JPG)");
    g_signal_connect (btn_open_file, "clicked", G_CALLBACK (on_open_file_clicked), NULL);
    gtk_header_bar_pack_start (GTK_HEADER_BAR (header), btn_open_file);

    GtkWidget *btn_open_folder = gtk_button_new_from_icon_name ("folder-open-symbolic");
    gtk_widget_set_tooltip_text (btn_open_folder, "Open folder");
    g_signal_connect (btn_open_folder, "clicked", G_CALLBACK (on_open_folder_clicked), NULL);
    gtk_header_bar_pack_start (GTK_HEADER_BAR (header), btn_open_folder);

    const char *path = g_file_test ("gui/resources/standart.png", G_FILE_TEST_EXISTS)
                       ? "gui/resources/standart.png"
                       : "resources/standart.png";
    load_image_from_path (path);

    drawing_area = gtk_drawing_area_new (); 
    gtk_widget_set_hexpand (drawing_area, TRUE);
    gtk_widget_set_vexpand (drawing_area, TRUE);
    gtk_drawing_area_set_draw_func (GTK_DRAWING_AREA (drawing_area), on_draw, NULL, NULL);
    
    GtkWidget *scrolled = gtk_scrolled_window_new ();
    gtk_widget_set_size_request (scrolled, 240, -1);
    gtk_widget_set_hexpand (scrolled, FALSE);

    file_list_box = gtk_list_box_new ();
    gtk_list_box_set_selection_mode (GTK_LIST_BOX (file_list_box), GTK_SELECTION_SINGLE);
    g_signal_connect (file_list_box, "row-activated", G_CALLBACK (on_file_row_activated), NULL);
    gtk_scrolled_window_set_child (GTK_SCROLLED_WINDOW (scrolled), file_list_box);

    GtkWidget *main_box = gtk_box_new (GTK_ORIENTATION_HORIZONTAL, 0);
    gtk_box_append (GTK_BOX (main_box), scrolled);
    gtk_box_append (GTK_BOX (main_box), gtk_separator_new (GTK_ORIENTATION_VERTICAL));
    gtk_box_append (GTK_BOX (main_box), drawing_area);

    gtk_window_set_child (GTK_WINDOW (window), main_box); 

    GtkEventController *motion = gtk_event_controller_motion_new ();
    g_signal_connect (motion, "motion", G_CALLBACK (on_motion), NULL);
    gtk_widget_add_controller (drawing_area, motion);

    GtkEventController *scroll = gtk_event_controller_scroll_new (GTK_EVENT_CONTROLLER_SCROLL_VERTICAL);
    g_signal_connect (scroll, "scroll", G_CALLBACK (on_scroll), drawing_area);
    gtk_widget_add_controller (drawing_area, scroll);

    GtkGesture *pan_drag = gtk_gesture_drag_new ();
    gtk_gesture_single_set_button (GTK_GESTURE_SINGLE (pan_drag), GDK_BUTTON_PRIMARY);
    g_signal_connect (pan_drag, "drag-begin", G_CALLBACK (on_pan_begin), drawing_area);
    g_signal_connect (pan_drag, "drag-update", G_CALLBACK (on_pan_update), drawing_area);
    gtk_widget_add_controller (drawing_area, GTK_EVENT_CONTROLLER (pan_drag));

    if (!gtk_widget_get_visible (window)) {
      gtk_widget_set_visible (window, TRUE);
    }
  }
  else {
    gtk_window_destroy (GTK_WINDOW (window));
  }

  return window;
}

int main (int argc, char **argv) {
  GtkApplication *app;
  int status;

  app = gtk_application_new ("viewer.example", G_APPLICATION_DEFAULT_FLAGS);
  g_signal_connect (app, "activate", G_CALLBACK (do_image), NULL);
  status = g_application_run (G_APPLICATION (app), argc, argv);
  g_object_unref (app);

  return status;
}
