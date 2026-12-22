#ifndef CANVAS_H
#define CANVAS_H

/**
 * @file canvas.h
 * @brief GTK canvas widget and viewport interaction.
 * @ingroup gui
 */

#include "app.h"

struct GuiCanvas {
  GuiApp* app;
  GtkWidget* area;
  PcbView view;
  gboolean fitted;
  gboolean has_target;
  double target[4];
  double mouse_x;
  double mouse_y;
  double last_drag_x;
  double last_drag_y;
  guint fast_timeout;
};

/** @brief Create the image canvas widget. 
 * @param[in] app Application state.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
GuiCanvas* gui_canvas_new(GuiApp* app);

/** @brief Release the canvas and its resources. 
 * @param[in] canvas Canvas object.
 * @return None.
 */
void gui_canvas_free(GuiCanvas* canvas);

/** @brief Return the GTK widget owned by the canvas. 
 * @param[in] canvas Canvas object.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
GtkWidget* gui_canvas_widget(const GuiCanvas* canvas);

/** @brief Schedule a canvas redraw. 
 * @param[in] canvas Canvas object.
 * @return None.
 */
void gui_canvas_queue_redraw(GuiCanvas* canvas);

/** @brief Reset the canvas viewport. 
 * @param[in] canvas Canvas object.
 * @return None.
 */
void gui_canvas_reset_view(GuiCanvas* canvas);

/** @brief Zoom the canvas to a world-space rectangle. 
 * @param[in] canvas Canvas object.
 * @param[in] x0 Left coordinate of the rectangle.
 * @param[in] y0 Top coordinate of the rectangle.
 * @param[in] x1 Right coordinate of the rectangle.
 * @param[in] y1 Bottom coordinate of the rectangle.
 * @return None.
 */
void gui_canvas_zoom_to_rect(GuiCanvas* canvas, double x0, double y0, double x1, double y1);

/** @brief Get the visible world-space rectangle. 
 * @param[in] canvas Canvas object.
 * @param[out] out Buffer that receives the generated path.
 * @return TRUE on success; otherwise FALSE.
 */
gboolean gui_canvas_get_viewport(const GuiCanvas* canvas, double out[4]);

#endif  // CANVAS_H
