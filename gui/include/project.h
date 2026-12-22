#ifndef PROJECT_H
#define PROJECT_H

/**
 * @file project.h
 * @brief Persistent registration results associated with an overview.
 * @ingroup gui
 */

#include <glib.h>

#include "app.h"
#include "registration.h"

struct Project {
  char* file;
  GKeyFile* keys;
  gint64 overview_size;
  gint64 overview_mtime;
};

/** @brief Open or create the project file for an overview. 
 * @param[in] overview_path Path to the overview image.
 * @return Pointer to the requested object or resource; NULL if unavailable.
 */
Project* project_open(const char* overview_path);

/** @brief Release a project and its stored data. 
 * @param[in] project Project object.
 * @return None.
 */
void project_free(Project* project);

/** @brief Look up cached registration results for a detail image. 
 * @param[in] project Project object.
 * @param[in] detail_path Path to the detail image.
 * @param[in,out] result Receives or identifies the operation result.
 * @return TRUE on success; otherwise FALSE.
 */
gboolean project_lookup(Project* project, const char* detail_path, RegistrationResult* result);

/** @brief Store registration results for a detail image. 
 * @param[in] project Project object.
 * @param[in] detail_path Path to the detail image.
 * @param[in] result Receives or identifies the operation result.
 * @return None.
 */
void project_store(Project* project, const char* detail_path, const RegistrationResult* result);

#endif  // PROJECT_H
