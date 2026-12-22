#ifndef FILES_H
#define FILES_H

/**
 * @file files.h
 * @brief GUI file browser for selecting image folders.
 * @ingroup gui
 */

#include "app.h"

struct GuiFiles {
  GuiApp* app;
  GtkWidget* box;
  GtkWidget* list;
  char* folder;
};

/** @brief Create the file browser panel. 
 * @param[in] app Application state.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
GuiFiles* gui_files_new(GuiApp* app);

/** @brief Release the file browser panel. 
 * @param[in] files File-list object.
 * @return None.
 */
void gui_files_free(GuiFiles* files);

/** @brief Return the GTK widget owned by the file browser. 
 * @param[in] files File-list object.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
GtkWidget* gui_files_widget(const GuiFiles* files);

/** @brief Display the contents of a folder. 
 * @param[in] files File-list object.
 * @param[in] folder_path Folder path.
 * @return None.
 */
void gui_files_set_folder(GuiFiles* files, const char* folder_path);

#endif  // FILES_H
