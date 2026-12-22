#ifndef DIALOGS_H
#define DIALOGS_H

/**
 * @file dialogs.h
 * @brief Dialogs for choosing overview and detail images.
 * @ingroup gui
 */

#include "app.h"

/** @brief Show the dialog for selecting an overview image. 
 * @param[in] app Application state.
 * @return None.
 */
void gui_dialog_open_overview(GuiApp* app);

/** @brief Show the dialog for selecting an image folder. 
 * @param[in] app Application state.
 * @return None.
 */
void gui_dialog_open_folder(GuiApp* app);

/** @brief Show the dialog for selecting detail images. 
 * @param[in] app Application state.
 * @return None.
 */
void gui_dialog_add_details(GuiApp* app);

/** @brief Show the dialog for adding all details from a folder. 
 * @param[in] app Application state.
 * @return None.
 */
void gui_dialog_add_details_folder(GuiApp* app);

#endif  // DIALOGS_H
