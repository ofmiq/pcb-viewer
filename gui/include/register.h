#ifndef REGISTER_H
#define REGISTER_H

/**
 * @file register.h
 * @brief Background registration jobs and overview lifetime management.
 * @ingroup gui
 */

#include "app.h"
#include "registration.h"

struct OverviewRef {
  PcbOverview* overview;
  gint refs;
  gboolean verified;
};

/** @brief Input and result state for one background registration task. */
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

/** @brief Create a reference-counted overview handle. 
 * @param[in] overview Reference overview image or object.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
OverviewRef* overview_ref_new(PcbOverview* overview);

/** @brief Acquire another reference to an overview handle. 
 * @param[in] ref Reference-counted overview handle.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
OverviewRef* overview_ref_acquire(OverviewRef* ref);

/** @brief Release an overview handle reference. 
 * @param[in] ref Reference-counted overview handle.
 * @return None.
 */
void overview_ref_release(OverviewRef* ref);

/** @brief Start registration jobs for the selected detail images. 
 * @param[in] app Application state.
 * @param[in] paths File system path.
 * @param[in] count Number of input elements.
 * @return None.
 */
void gui_register_details(GuiApp* app, char** paths, guint count);

#endif  // REGISTER_H
