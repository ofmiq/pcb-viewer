#ifndef FILES_H
#define FILES_H

#include "app.h"

struct GuiFiles {
  GuiApp* app;
  GtkWidget* box;
  GtkWidget* list;
  char* folder;
};

GuiFiles* gui_files_new(GuiApp* app);
void gui_files_free(GuiFiles* files);
GtkWidget* gui_files_widget(const GuiFiles* files);

void gui_files_set_folder(GuiFiles* files, const char* folder_path);

#endif  // FILES_H
