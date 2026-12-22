#ifndef GUI_H
#define GUI_H

/**
 * @file gui.h
 * @brief Application entry point for the GTK interface.
 * @ingroup gui
 */

#include <gtk/gtk.h>

/** @brief Start the GTK application. 
 * @param[in] argc Number of command-line arguments.
 * @param[in] argv Command-line argument array.
 * @return Operation status or computed integer value.
 */
int show_image(int argc, char** argv);

#endif  // GUI_H
