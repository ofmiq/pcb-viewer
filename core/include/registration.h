#ifndef REGISTRATION_H
#define REGISTRATION_H

typedef struct {
  double H[9];
  int ok;
  int inliers;
  int matches;
  double rmse;
  int level;
  int detail_w;
  int detail_h;
} RegistrationResult;

typedef struct PcbOverview PcbOverview;

PcbOverview* pcb_overview_create(const char* path);
void pcb_overview_free(PcbOverview* overview);

void pcb_overview_get_size(const PcbOverview* overview, int* width, int* height);

int pcb_register(const PcbOverview* overview, const char* detail_path, RegistrationResult* result);

#endif  // REGISTRATION_H
