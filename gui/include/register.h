#ifndef REGISTER_H
#define REGISTER_H

#include "app.h"
#include "registration.h"

struct OverviewRef {
  PcbOverview* overview;
  gint refs;
};

typedef struct {
  GuiApp* app;
  OverviewRef* overview;
  char* path;
  guint generation;
  RegistrationResult result;
  int status;
} RegisterJob;

OverviewRef* overview_ref_new(PcbOverview* overview);
OverviewRef* overview_ref_acquire(OverviewRef* ref);
void overview_ref_release(OverviewRef* ref);

void gui_register_detail(GuiApp* app, const char* path);

#endif  // REGISTER_H
