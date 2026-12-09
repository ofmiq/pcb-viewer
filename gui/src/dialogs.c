#include "dialogs.h"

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

static void on_details_chosen(GObject* source, GAsyncResult* result, gpointer user_data) {
  GuiApp* app = user_data;
  GListModel* files = gtk_file_dialog_open_multiple_finish(GTK_FILE_DIALOG(source), result, NULL);
  if (files == NULL) {
    return;
  }

  guint count = g_list_model_get_n_items(files);
  for (guint i = 0; i < count; i++) {
    GFile* file = g_list_model_get_item(files, i);
    char* path = g_file_get_path(file);
    if (path != NULL) {
      gui_register_detail(app, path);
    }
    g_free(path);
    g_object_unref(file);
  }
  g_object_unref(files);
}

void gui_dialog_add_details(GuiApp* app) {
  if (app->overview_path == NULL) {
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
