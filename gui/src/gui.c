/**
 * @file gui.c
 * @brief GTK application and user-interface implementation.
 * @ingroup gui
 */

#include "gui.h"

#include "app.h"
#include "canvas.h"
#include "dialogs.h"
#include "files.h"
#include "gui_config.h"
#include "layers.h"

static void on_open_overview_clicked(GtkButton* button, gpointer user_data) {
  (void)button;
  gui_dialog_open_overview(user_data);
}

static void on_open_folder_clicked(GtkButton* button, gpointer user_data) {
  (void)button;
  gui_dialog_open_folder(user_data);
}

static void on_add_details_clicked(GtkButton* button, gpointer user_data) {
  (void)button;
  gui_dialog_add_details(user_data);
}

static void on_add_folder_clicked(GtkButton* button, gpointer user_data) {
  (void)button;
  gui_dialog_add_details_folder(user_data);
}

static void on_window_destroy(GtkWidget* widget, gpointer user_data) {
  (void)widget;
  GuiApp* app = user_data;
  app->closing = TRUE;
  app->window = NULL;
  app->status_label = NULL;
  app->spinner = NULL;
}

static void add_header_button(GtkWidget* header, const char* icon, const char* tooltip,
                              GCallback callback, GuiApp* app) {
  GtkWidget* button = gtk_button_new_from_icon_name(icon);
  gtk_widget_set_tooltip_text(button, tooltip);
  g_signal_connect(button, "clicked", callback, app);
  gtk_header_bar_pack_start(GTK_HEADER_BAR(header), button);
}

static GtkWidget* make_status_bar(GuiApp* app) {
  GtkWidget* box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
  gtk_widget_set_margin_start(box, 8);
  gtk_widget_set_margin_end(box, 8);
  gtk_widget_set_margin_bottom(box, 6);

  app->spinner = gtk_spinner_new();
  gtk_box_append(GTK_BOX(box), app->spinner);

  app->status_label = gtk_label_new("");
  gtk_label_set_xalign(GTK_LABEL(app->status_label), 0.0);
  gtk_label_set_wrap(GTK_LABEL(app->status_label), TRUE);
  gtk_widget_set_hexpand(app->status_label, TRUE);
  gtk_box_append(GTK_BOX(box), app->status_label);
  return box;
}

static GtkWidget* make_sidebar(GuiApp* app) {
  GtkWidget* sidebar = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
  gtk_widget_set_size_request(sidebar, SIDEBAR_WIDTH, -1);
  gtk_widget_set_hexpand(sidebar, FALSE);

  gtk_box_append(GTK_BOX(sidebar), gui_files_widget(app->files));
  gtk_box_append(GTK_BOX(sidebar), gtk_separator_new(GTK_ORIENTATION_HORIZONTAL));
  gtk_box_append(GTK_BOX(sidebar), gui_layers_widget(app->layers));
  gtk_box_append(GTK_BOX(sidebar), make_status_bar(app));
  return sidebar;
}

static void load_default_overview(GuiApp* app) {
  const char* path = g_file_test("gui/resources/standart.png", G_FILE_TEST_EXISTS)
                         ? "gui/resources/standart.png"
                         : "resources/standart.png";
  if (g_file_test(path, G_FILE_TEST_EXISTS)) {
    gui_app_load_overview(app, path);
  }
}

static void build_window(GuiApp* app, GtkApplication* gtk_app) {
  app->window = gtk_application_window_new(gtk_app);
  gtk_window_set_title(GTK_WINDOW(app->window), "PCB Viewer");
  gtk_window_set_default_size(GTK_WINDOW(app->window), 1200, 760);
  g_signal_connect(app->window, "destroy", G_CALLBACK(on_window_destroy), app);

  GtkWidget* header = gtk_header_bar_new();
  gtk_window_set_titlebar(GTK_WINDOW(app->window), header);
  add_header_button(header, "image-x-generic-symbolic", "Open PCB overview image (PNG/JPG)",
                    G_CALLBACK(on_open_overview_clicked), app);
  add_header_button(header, "folder-open-symbolic", "Open folder",
                    G_CALLBACK(on_open_folder_clicked), app);
  add_header_button(header, "list-add-symbolic", "Add detail images (registration)",
                    G_CALLBACK(on_add_details_clicked), app);
  add_header_button(header, "view-grid-symbolic", "Add all images from a folder as details",
                    G_CALLBACK(on_add_folder_clicked), app);

  app->canvas = gui_canvas_new(app);
  app->files = gui_files_new(app);
  app->layers = gui_layers_new(app);

  GtkWidget* main_box = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_box_append(GTK_BOX(main_box), make_sidebar(app));
  gtk_box_append(GTK_BOX(main_box), gtk_separator_new(GTK_ORIENTATION_VERTICAL));
  gtk_box_append(GTK_BOX(main_box), gui_canvas_widget(app->canvas));
  gtk_window_set_child(GTK_WINDOW(app->window), main_box);

  load_default_overview(app);
  gtk_window_present(GTK_WINDOW(app->window));
}

static void on_activate(GApplication* gtk_app, gpointer user_data) {
  GuiApp* app = user_data;
  if (app->window != NULL) {
    gtk_window_present(GTK_WINDOW(app->window));
  } else {
    build_window(app, GTK_APPLICATION(gtk_app));
  }
}

int show_image(int argc, char** argv) {
  GuiApp* app = gui_app_new();
  if (app->scene == NULL) {
    g_printerr("Failed to create the scene\n");
    gui_app_free(app);
    return 1;
  }

  GtkApplication* gtk_app = gtk_application_new("viewer.example", G_APPLICATION_DEFAULT_FLAGS);
  g_signal_connect(gtk_app, "activate", G_CALLBACK(on_activate), app);
  int status = g_application_run(G_APPLICATION(gtk_app), argc, argv);
  g_object_unref(gtk_app);

  gui_app_free(app);
  return status;
}
