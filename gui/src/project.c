/**
 * @file project.c
 * @brief GTK application and user-interface implementation.
 * @ingroup gui
 */

#include "project.h"

#include <glib/gstdio.h>
#include <string.h>

#include "gui_config.h"

#define PROJECT_VERSION 1

static gboolean file_stamp(const char* path, gint64* size, gint64* mtime) {
  GStatBuf st;
  if (g_stat(path, &st) != 0) {
    return FALSE;
  }
  *size = (gint64)st.st_size;
  *mtime = (gint64)st.st_mtime;
  return TRUE;
}

static char* path_hash(const char* path) {
  char* absolute = g_canonicalize_filename(path, NULL);
  char* hash = g_compute_checksum_for_string(G_CHECKSUM_SHA1, absolute, -1);
  g_free(absolute);
  return hash;
}

static void write_header(Project* project, const char* overview_path) {
  char* absolute = g_canonicalize_filename(overview_path, NULL);
  g_key_file_set_integer(project->keys, "overview", "version", PROJECT_VERSION);
  g_key_file_set_string(project->keys, "overview", "path", absolute);
  g_key_file_set_int64(project->keys, "overview", "size", project->overview_size);
  g_key_file_set_int64(project->keys, "overview", "mtime", project->overview_mtime);
  g_free(absolute);
}

static gboolean header_matches(const Project* project) {
  GKeyFile* keys = project->keys;
  return g_key_file_get_integer(keys, "overview", "version", NULL) == PROJECT_VERSION &&
         g_key_file_get_int64(keys, "overview", "size", NULL) == project->overview_size &&
         g_key_file_get_int64(keys, "overview", "mtime", NULL) == project->overview_mtime;
}

Project* project_open(const char* overview_path) {
  Project* project = g_new0(Project, 1);
  project->keys = g_key_file_new();
  file_stamp(overview_path, &project->overview_size, &project->overview_mtime);

  char* dir = g_build_filename(g_get_user_cache_dir(), CACHE_SUBDIR, PROJECT_SUBDIR, NULL);
  g_mkdir_with_parents(dir, 0755);
  char* hash = path_hash(overview_path);
  char* name = g_strconcat(hash, ".ini", NULL);
  project->file = g_build_filename(dir, name, NULL);
  g_free(name);
  g_free(hash);
  g_free(dir);

  if (!g_key_file_load_from_file(project->keys, project->file, G_KEY_FILE_NONE, NULL) ||
      !header_matches(project)) {
    g_key_file_free(project->keys);
    project->keys = g_key_file_new();
  }
  write_header(project, overview_path);
  return project;
}

void project_free(Project* project) {
  if (project == NULL) {
    return;
  }
  g_key_file_free(project->keys);
  g_free(project->file);
  g_free(project);
}

gboolean project_lookup(Project* project, const char* detail_path, RegistrationResult* result) {
  char* absolute = g_canonicalize_filename(detail_path, NULL);
  char* group = g_compute_checksum_for_string(G_CHECKSUM_SHA1, absolute, -1);
  g_free(absolute);

  gboolean found = FALSE;
  gint64 size = 0;
  gint64 mtime = 0;
  gsize count = 0;
  double* h = NULL;

  if (g_key_file_has_group(project->keys, group) && file_stamp(detail_path, &size, &mtime) &&
      g_key_file_get_int64(project->keys, group, "size", NULL) == size &&
      g_key_file_get_int64(project->keys, group, "mtime", NULL) == mtime) {
    h = g_key_file_get_double_list(project->keys, group, "H", &count, NULL);
  }

  if (h != NULL && count == 9) {
    memset(result, 0, sizeof(*result));
    for (int i = 0; i < 9; ++i) {
      result->H[i] = h[i];
    }
    result->ok = 1;
    result->inliers = g_key_file_get_integer(project->keys, group, "inliers", NULL);
    result->matches = g_key_file_get_integer(project->keys, group, "matches", NULL);
    result->rmse = g_key_file_get_double(project->keys, group, "rmse", NULL);
    result->level = g_key_file_get_integer(project->keys, group, "level", NULL);
    result->detail_w = g_key_file_get_integer(project->keys, group, "detail_w", NULL);
    result->detail_h = g_key_file_get_integer(project->keys, group, "detail_h", NULL);
    found = result->detail_w > 0 && result->detail_h > 0;
  }

  g_free(h);
  g_free(group);
  return found;
}

void project_store(Project* project, const char* detail_path, const RegistrationResult* result) {
  gint64 size = 0;
  gint64 mtime = 0;
  if (!result->ok || !file_stamp(detail_path, &size, &mtime)) {
    return;
  }

  char* absolute = g_canonicalize_filename(detail_path, NULL);
  char* group = g_compute_checksum_for_string(G_CHECKSUM_SHA1, absolute, -1);

  GKeyFile* keys = project->keys;
  g_key_file_set_string(keys, group, "path", absolute);
  g_key_file_set_int64(keys, group, "size", size);
  g_key_file_set_int64(keys, group, "mtime", mtime);
  g_key_file_set_integer(keys, group, "inliers", result->inliers);
  g_key_file_set_integer(keys, group, "matches", result->matches);
  g_key_file_set_double(keys, group, "rmse", result->rmse);
  g_key_file_set_integer(keys, group, "level", result->level);
  g_key_file_set_integer(keys, group, "detail_w", result->detail_w);
  g_key_file_set_integer(keys, group, "detail_h", result->detail_h);
  g_key_file_set_double_list(keys, group, "H", (double*)result->H, 9);

  g_key_file_save_to_file(keys, project->file, NULL);
  g_free(group);
  g_free(absolute);
}
