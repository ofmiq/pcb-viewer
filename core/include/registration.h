#ifndef REGISTRATION_H
#define REGISTRATION_H

/**
 * @file registration.h
 * @brief PCB detail-to-overview image registration interface.
 * @ingroup core
 */

/** @brief Homography and quality metrics for a detail image. */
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

/** @brief Load and prepare the reference overview image. 
 * @param[in] path Input file path.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
PcbOverview* pcb_overview_create(const char* path);

/** @brief Release a prepared overview image. 
 * @param[in] overview Reference overview image or object.
 * @return None.
 */
void pcb_overview_free(PcbOverview* overview);

/** @brief Get the dimensions of the overview image. 
 * @param[in] overview Reference overview image or object.
 * @param[out] width Receives or specifies the image width in pixels.
 * @param[out] height Receives or specifies the image height in pixels.
 * @return None.
 */
void pcb_overview_get_size(const PcbOverview* overview, int* width, int* height);

/** @brief Register a detail image against the overview. 
 * @param[in] overview Reference overview image or object.
 * @param[in] detail_path Path to the detail image.
 * @param[in,out] result Receives or identifies the operation result.
 * @return Operation status or computed integer value.
 */
int pcb_register(const PcbOverview* overview, const char* detail_path, RegistrationResult* result);

#endif  // REGISTRATION_H
