#ifndef REGISTRATION_H
#define REGISTRATION_H

#include "corners.h"
#include "image.h"

typedef struct {
  double H[9];
  int ok;
  int inliers;
  int matches;
  double rmse;
  int level;
} RegistrationResult;

typedef struct {
  int raw_w, raw_h;
  PcbImage* work;
  Keypoint* keypoints;
  int count;
  Descriptor* descriptors;
} PcbOverview;

PcbOverview* pcb_overview_create(const char* path);
void pcb_overview_free(PcbOverview* ov);

void pcb_overview_get_size(const PcbOverview* ov, int* width, int* height);

int pcb_register(const PcbOverview* ov, const char* detail_path, RegistrationResult* res);

#endif
