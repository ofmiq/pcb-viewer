#ifndef PROJECT_H
#define PROJECT_H

#include <glib.h>

#include "app.h"
#include "registration.h"

struct Project {
  char* file;
  GKeyFile* keys;
  gint64 overview_size;
  gint64 overview_mtime;
};

Project* project_open(const char* overview_path);
void project_free(Project* project);

gboolean project_lookup(Project* project, const char* detail_path, RegistrationResult* result);
void project_store(Project* project, const char* detail_path, const RegistrationResult* result);

#endif  // PROJECT_H
