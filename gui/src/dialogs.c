/**
 * @file dialogs.c
 * @brief GTK application and user-interface implementation.
 * @ingroup gui
 */

#include "dialogs.h"

#include <string.h>

#include "files.h"
#include "register.h"

static GListStore* make_image_filters(void) {
  GtkFileFilter* filter = gtk_file_filter_new();
  gtk_file_filter_set_name(filter, "Images (*.png, *.jpg)");
  gtk_file_filter_add_mime_type(filter, "image/png");
  gtk_file_filter_add_mime_type(filter, "image/jpeg");

  GListStore* filters = g_list_store_new(GTK_TYPE_FILE_FILTER);
  g_list_store_append(filters, filter);
  g_object_unref(filter);
  return filters;
}

static void on_overview_chosen(GObject* source, GAsyncResult* result, gpointer user_data) {
  GuiApp* app = user_data;
  GFile* file = gtk_file_dialog_open_finish(GTK_FILE_DIALOG(source), result, NULL);
  if (file == NULL) {
    return;
  }

  char* path = g_file_get_path(file);
  if (path != NULL) {
    gui_app_load_overview(app, path);
  }
  g_free(path);
  g_object_unref(file);
}

void gui_dialog_open_overview(GuiApp* app) {
  GtkFileDialog* dialog = gtk_file_dialog_new();
  gtk_file_dialog_set_title(dialog, "Open PCB Overview Image");
  GListStore* filters = make_image_filters();
  gtk_file_dialog_set_filters(dialog, G_LIST_MODEL(filters));
  gtk_file_dialog_open(dialog, GTK_WINDOW(app->window), NULL, on_overview_chosen, app);
  g_object_unref(filters);
  g_object_unref(dialog);
}

static void on_folder_chosen(GObject* source, GAsyncResult* result, gpointer user_data) {
  GuiApp* app = user_data;
  GFile* folder = gtk_file_dialog_select_folder_finish(GTK_FILE_DIALOG(source), result, NULL);
  if (folder == NULL) {
    return;
  }

  char* path = g_file_get_path(folder);
  if (path != NULL) {
    gui_files_set_folder(app->files, path);
  }
  g_free(path);
  g_object_unref(folder);
}

void gui_dialog_open_folder(GuiApp* app) {
  GtkFileDialog* dialog = gtk_file_dialog_new();
  gtk_file_dialog_set_title(dialog, "Select Project / PCB Folder");
  gtk_file_dialog_select_folder(dialog, GTK_WINDOW(app->window), NULL, on_folder_chosen, app);
  g_object_unref(dialog);
}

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
  char* name_a = g_path_get_basename(*(char* const*)a);
  char* name_b = g_path_get_basename(*(char* const*)b);
  char* key_a = g_utf8_collate_key_for_filename(name_a, -1);
  char* key_b = g_utf8_collate_key_for_filename(name_b, -1);
  int result = strcmp(key_a, key_b);
  g_free(name_a);
  g_free(name_b);
  g_free(key_a);
  g_free(key_b);
  return result;
}

static void on_details_chosen(GObject* source, GAsyncResult* result, gpointer user_data) {
  GuiApp* app = user_data;
  GListModel* files = gtk_file_dialog_open_multiple_finish(GTK_FILE_DIALOG(source), result, NULL);
  if (files == NULL) {
    return;
  }

  GPtrArray* paths = g_ptr_array_new_with_free_func(g_free);
  guint count = g_list_model_get_n_items(files);
  for (guint i = 0; i < count; ++i) {
    GFile* file = g_list_model_get_item(files, i);
    char* path = g_file_get_path(file);
    if (path != NULL) {
      g_ptr_array_add(paths, path);
    }
    g_object_unref(file);
  }
  g_object_unref(files);

  g_ptr_array_sort(paths, compare_names);
  gui_register_details(app, (char**)paths->pdata, paths->len);
  g_ptr_array_free(paths, TRUE);
}

void gui_dialog_add_details(GuiApp* app) {
  if (app->overview_loading || app->overview_path == NULL) {
    gui_app_set_status(app, "Please open an overview image first");
    return;
  }

  GtkFileDialog* dialog = gtk_file_dialog_new();
  gtk_file_dialog_set_title(dialog, "Add Detail Images");
  GListStore* filters = make_image_filters();
  gtk_file_dialog_set_filters(dialog, G_LIST_MODEL(filters));
  gtk_file_dialog_open_multiple(dialog, GTK_WINDOW(app->window), NULL, on_details_chosen, app);
  g_object_unref(filters);
  g_object_unref(dialog);
}

static void on_details_folder_chosen(GObject* source, GAsyncResult* result, gpointer user_data) {
  GuiApp* app = user_data;
  GFile* folder = gtk_file_dialog_select_folder_finish(GTK_FILE_DIALOG(source), result, NULL);
  if (folder == NULL) {
    return;
  }

  char* dir = g_file_get_path(folder);
  g_object_unref(folder);
  GDir* handle = dir != NULL ? g_dir_open(dir, 0, NULL) : NULL;
  if (handle == NULL) {
    g_free(dir);
    return;
  }

  char* overview = g_canonicalize_filename(app->overview_path, NULL);
  GPtrArray* paths = g_ptr_array_new_with_free_func(g_free);
  const char* name;
  while ((name = g_dir_read_name(handle)) != NULL) {
    char* path = g_build_filename(dir, name, NULL);
    char* absolute = g_canonicalize_filename(path, NULL);
    // The overview itself is not a detail.
    if (is_image_name(name) && g_strcmp0(absolute, overview) != 0) {
      g_ptr_array_add(paths, path);
    } else {
      g_free(path);
    }
    g_free(absolute);
  }
  g_dir_close(handle);

  g_ptr_array_sort(paths, compare_names);
  gui_app_set_status(app, "Found %u detail images in %s", paths->len, dir);
  gui_register_details(app, (char**)paths->pdata, paths->len);
  g_ptr_array_free(paths, TRUE);
  g_free(overview);
  g_free(dir);
}

void gui_dialog_add_details_folder(GuiApp* app) {
  if (app->overview_loading || app->overview_path == NULL) {
    gui_app_set_status(app, "Please open an overview image first");
    return;
  }

  GtkFileDialog* dialog = gtk_file_dialog_new();
  gtk_file_dialog_set_title(dialog, "Add All Images From a Folder as Details");
  gtk_file_dialog_select_folder(dialog, GTK_WINDOW(app->window), NULL, on_details_folder_chosen,
                                app);
  g_object_unref(dialog);
}
