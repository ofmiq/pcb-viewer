#ifndef CANVAS_H
#define CANVAS_H

#include "app.h"

struct GuiCanvas {
  GuiApp* app;
  GtkWidget* area;
  PcbView view;
  gboolean fitted;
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

#endif  // CANVAS_H
