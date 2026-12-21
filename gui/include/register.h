#ifndef REGISTER_H
#define REGISTER_H

#include "app.h"
#include "registration.h"

struct OverviewRef {
  PcbOverview* overview;
  gint refs;
  gboolean verified;
};

typedef struct {
  GuiApp* app;
  OverviewRef* overview;
  char* overview_path;
  char* path;
  guint serial;
  guint generation;
  RegistrationResult result;
  int status;
} RegisterJob;

OverviewRef* overview_ref_new(PcbOverview* overview);
OverviewRef* overview_ref_acquire(OverviewRef* ref);
void overview_ref_release(OverviewRef* ref);

void gui_register_details(GuiApp* app, char** paths, guint count);

#endif  // REGISTER_H
