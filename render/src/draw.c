#include "draw.h"

void draw_image(cairo_t* cr, cairo_surface_t* img, const Camera* cam){
    cairo_save(cr);

    cairo_set_source_rgb(cr, 0.15 , 0.15, 0.15);
    cairo_paint(cr);

    cairo_scale(cr, cam->zoom, cam->zoom);
    cairo_translate(cr, -cam->x, -cam->y);

    cairo_set_source_surface(cr, img, 0, 0);
    cairo_paint(cr);

    cairo_restore(cr);
}
