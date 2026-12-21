#ifndef CANVAS_H
#define CANVAS_H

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

GuiCanvas* gui_canvas_new(GuiApp* app);
void gui_canvas_free(GuiCanvas* canvas);
GtkWidget* gui_canvas_widget(const GuiCanvas* canvas);

void gui_canvas_queue_redraw(GuiCanvas* canvas);
void gui_canvas_reset_view(GuiCanvas* canvas);

void gui_canvas_zoom_to_rect(GuiCanvas* canvas, double x0, double y0, double x1, double y1);

gboolean gui_canvas_get_viewport(const GuiCanvas* canvas, double out[4]);

#endif  // CANVAS_H
