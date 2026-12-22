#ifndef APP_H
#define APP_H

/**
 * @file app.h
 * @brief Application state and lifecycle.
 * @ingroup gui
 */

#include <gtk/gtk.h>

#include "scene.h"

/** @brief Top-level GTK application state. */
typedef struct GuiCanvas GuiCanvas;
typedef struct GuiFiles GuiFiles;
typedef struct GuiLayers GuiLayers;
typedef struct OverviewRef OverviewRef;
typedef struct Project Project;

/** @brief Top-level GTK application state. */
typedef struct {
  GtkWidget* window;
  GtkWidget* status_label;
  GtkWidget* spinner;
  gboolean closing;

  GuiCanvas* canvas;
  GuiFiles* files;
  GuiLayers* layers;

  PcbScene* scene;
  char* overview_path;
  OverviewRef* overview;
  guint generation;
  Project* project;
  gboolean register_busy;
  gboolean zoom_pending;
  int pending;
  int active_tasks;
  guint overview_request;
  gboolean overview_loading;
  gint redraw_pending;
} GuiApp;

/** @brief Create and initialize application state.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
GuiApp* gui_app_new(void);

/** @brief Release application state and owned resources.
 * @param[in] app Application state.
 * @return None.
 */
void gui_app_free(GuiApp* app);

/** @brief Load an overview image into the application.
 * @param[in] app Application state.
 * @param[in] path Input file path.
 * @return TRUE on success; otherwise FALSE.
 */
gboolean gui_app_load_overview(GuiApp* app, const char* path);

/** @brief Update the application status message.
 * @param[in] app Application state.
 * @param[in] format Input value used by the operation.
 * @return None.
 */
void gui_app_set_status(GuiApp* app, const char* format, ...) G_GNUC_PRINTF(2, 3);

/** @brief Refresh the application busy indicator.
 * @param[in] app Application state.
 * @return None.
 */
void gui_app_update_busy(GuiApp* app);

#endif  // APP_H
