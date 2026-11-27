#include <cairo.h>
#include <stdio.h>
#include <stdlib.h>

#include "pcb/scene.h"
#include "pcb/view.h"

/* Draws the scene into a png.
   render_demo overview.png out.png [frame.png scale tx ty]
   The frame is put over the overview and selected. */
int main(int argc, char** argv) {
  if (argc < 3) {
    printf("usage: %s overview.png out.png [frame.png scale tx ty]\n", argv[0]);
    return 2;
  }
  int width = 1000;
  int height = 700;

  PcbScene* scene = scene_create();
  if (scene_set_overview(scene, argv[1]) != 0) {
    printf("can't load %s\n", argv[1]);
    return 1;
  }

  if (argc >= 7) {
    double scale = atof(argv[4]);
    double H[9] = {scale, 0, atof(argv[5]), 0, scale, atof(argv[6]), 0, 0, 1};
    int id = scene_add_layer(scene, argv[3], H);
    if (id < 0) {
      printf("can't add frame %s\n", argv[3]);
      return 1;
    }
    scene_set_layer_selected(scene, id, 1);
  }

  double world_w, world_h;
  scene_get_world_size(scene, &world_w, &world_h);
  PcbView view;
  view_fit(&view, world_w, world_h, width, height);

  cairo_surface_t* out = cairo_image_surface_create(CAIRO_FORMAT_RGB24, width, height);
  cairo_t* cr = cairo_create(out);
  scene_draw(scene, &view, cr, width, height);
  cairo_destroy(cr);

  if (cairo_surface_write_to_png(out, argv[2]) != CAIRO_STATUS_SUCCESS) {
    printf("can't write %s\n", argv[2]);
    return 1;
  }
  printf("world %.0fx%.0f, scale %.3f -> %s\n", world_w, world_h, view.scale, argv[2]);

  cairo_surface_destroy(out);
  scene_free(scene);
  return 0;
}
