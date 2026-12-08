#ifndef PCB_VIEW_H
#define PCB_VIEW_H

typedef struct {
  double scale;
  double tx;
  double ty;
} PcbView;

void view_fit(PcbView* v, double world_w, double world_h, int width, int height);

void view_zoom_at(PcbView* v, double screen_x, double screen_y, double factor);

void view_pan(PcbView* v, double dx, double dy);

void view_clamp(PcbView* v, double world_w, double world_h, int width, int height);

int view_sees_rect(const PcbView* v, int width, int height, double x0, double y0, double x1,
                   double y1);

void view_screen_to_world(const PcbView* v, double sx, double sy, double* wx, double* wy);
void view_world_to_screen(const PcbView* v, double wx, double wy, double* sx, double* sy);

#endif
