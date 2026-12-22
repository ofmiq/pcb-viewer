/**
 * @file files.c
 * @brief GTK application and user-interface implementation.
 * @ingroup gui
 */

#include "files.h"

#include <string.h>

static gboolean is_image_name(const char* name) {
  static const char* const kSuffixes[] = {".png", ".jpg", ".jpeg"};
  char* lower = g_ascii_strdown(name, -1);
  gboolean result = FALSE;
  for (guint i = 0; i < G_N_ELEMENTS(kSuffixes) && !result; ++i) {
    result = g_str_has_suffix(lower, kSuffixes[i]);
  }
  g_free(lower);
  return result;
}

static gint compare_names(gconstpointer a, gconstpointer b) {
  char* key_a = g_utf8_collate_key_for_filename(*(char* const*)a, -1);
  char* key_b = g_utf8_collate_key_for_filename(*(char* const*)b, -1);
  int result = strcmp(key_a, key_b);
  g_free(key_a);
  g_free(key_b);
  return result;
}

static void on_row_activated(GtkListBox* list, GtkListBoxRow* row, gpointer user_data) {
  (void)list;
  GuiFiles* files = user_data;
  if (row == NULL || files->folder == NULL) {
    return;
  }

  GtkWidget* label = gtk_list_box_row_get_child(row);
  char* path = g_build_filename(files->folder, gtk_label_get_text(GTK_LABEL(label)), NULL);
  gui_app_load_overview(files->app, path);
  g_free(path);
}

GuiFiles* gui_files_new(GuiApp* app) {
  GuiFiles* files = g_new0(GuiFiles, 1);
  files->app = app;

  files->box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 4);
  gtk_widget_set_vexpand(files->box, TRUE);

  GtkWidget* title = gtk_label_new("Files in folder");
  gtk_label_set_xalign(GTK_LABEL(title), 0.0);
  gtk_widget_set_margin_start(title, 8);
  gtk_box_append(GTK_BOX(files->box), title);

  GtkWidget* scrolled = gtk_scrolled_window_new();
  gtk_widget_set_vexpand(scrolled, TRUE);
  files->list = gtk_list_box_new();
  gtk_list_box_set_selection_mode(GTK_LIST_BOX(files->list), GTK_SELECTION_SINGLE);
  g_signal_connect(files->list, "row-activated", G_CALLBACK(on_row_activated), files);
  gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scrolled), files->list);
  gtk_box_append(GTK_BOX(files->box), scrolled);
  return files;
}

void gui_files_free(GuiFiles* files) {
  if (files == NULL) {
    return;
  }
  g_free(files->folder);
  g_free(files);
}

GtkWidget* gui_files_widget(const GuiFiles* files) { return files->box; }

void gui_files_set_folder(GuiFiles* files, const char* folder_path) {
  GtkWidget* child;
  while ((child = gtk_widget_get_first_child(files->list)) != NULL) {
    gtk_list_box_remove(GTK_LIST_BOX(files->list), child);
  }

  g_free(files->folder);
  files->folder = g_strdup(folder_path);

  GDir* dir = g_dir_open(folder_path, 0, NULL);
  if (dir == NULL) {
    return;
  }

  GPtrArray* names = g_ptr_array_new_with_free_func(g_free);
  const char* name;
  while ((name = g_dir_read_name(dir)) != NULL) {
    if (is_image_name(name)) {
      g_ptr_array_add(names, g_strdup(name));
    }
  }
  g_dir_close(dir);
  g_ptr_array_sort(names, compare_names);

  for (guint i = 0; i < names->len; ++i) {
    GtkWidget* label = gtk_label_new(g_ptr_array_index(names, i));
    gtk_label_set_xalign(GTK_LABEL(label), 0.0);
    gtk_widget_set_margin_start(label, 8);
    gtk_widget_set_margin_end(label, 8);
    gtk_widget_set_margin_top(label, 4);
    gtk_widget_set_margin_bottom(label, 4);
    gtk_list_box_append(GTK_LIST_BOX(files->list), label);
  }
  g_ptr_array_free(names, TRUE);
}
