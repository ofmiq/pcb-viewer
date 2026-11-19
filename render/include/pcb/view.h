#ifndef PCB_VIEW_H
#define PCB_VIEW_H

/* screen = world * scale + (tx, ty); world = overview pixels */
typedef struct {
  double scale, tx, ty;
} PcbView;

/* Fit the whole world into the window, centered. */
void view_fit(PcbView* v, double world_w, double world_h, int width, int height);

/* Zoom by factor around a screen point; the world point under it stays put. */
void view_zoom_at(PcbView* v, double screen_x, double screen_y, double factor);

/* Move the view by (dx, dy) screen pixels. */
void view_pan(PcbView* v, double dx, double dy);

/* Keep the world inside the window; center it if it is smaller. */
void view_clamp(PcbView* v, double world_w, double world_h, int width, int height);

void view_screen_to_world(const PcbView* v, double sx, double sy, double* wx, double* wy);
void view_world_to_screen(const PcbView* v, double wx, double wy, double* sx, double* sy);

#endif  // PCB_VIEW_H
