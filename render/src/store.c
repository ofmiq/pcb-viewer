/**
 * @file store.c
 * @brief Tiled image rendering and scene management implementation.
 * @ingroup render
 */

#include "store.h"

#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include "render_config.h"

void store_tile_path(char* out, int size, const char* dir, TileKey key) {
  snprintf(out, size, "%s/%d/%d_%d_%d.tile", dir, key.owner, key.level, key.tx, key.ty);
}

int store_make_dir(const char* path) {
  char buf[512];
  if (strlen(path) >= sizeof(buf)) {
    return -1;
  }
  strcpy(buf, path);

  for (char* p = buf + 1; *p != '\0'; ++p) {
    if (*p == '/') {
      *p = '\0';
      mkdir(buf, 0755);
      *p = '/';
    }
  }
  mkdir(buf, 0755);

  struct stat info;
  if (stat(buf, &info) != 0 || !S_ISDIR(info.st_mode)) {
    return -1;
  }
  return 0;
}

int store_save(const char* dir, TileKey key, cairo_surface_t* tile) {
  char folder[512];
  snprintf(folder, sizeof(folder), "%s/%d", dir, key.owner);
  if (store_make_dir(folder) != 0) {
    return -1;
  }

  char path[600];
  char temp[610];
  store_tile_path(path, sizeof(path), dir, key);
  snprintf(temp, sizeof(temp), "%s.tmp", path);

  FILE* f = fopen(temp, "wb");
  if (f == NULL) {
    return -1;
  }

  int w = cairo_image_surface_get_width(tile);
  int h = cairo_image_surface_get_height(tile);
  int stride = cairo_image_surface_get_stride(tile);
  cairo_surface_flush(tile);
  unsigned char* data = cairo_image_surface_get_data(tile);

  int format = (int)cairo_image_surface_get_format(tile);
  int ok = fwrite(&w, sizeof(int), 1, f) == 1 && fwrite(&h, sizeof(int), 1, f) == 1 &&
           fwrite(&format, sizeof(int), 1, f) == 1;
  for (int y = 0; ok && y < h; ++y) {
    ok = fwrite(data + y * stride, 4, w, f) == (size_t)w;
  }
  if (fclose(f) != 0) {
    ok = 0;
  }

  if (!ok || rename(temp, path) != 0) {
    remove(temp);
    return -1;
  }
  return 0;
}

cairo_surface_t* store_load(const char* dir, TileKey key) {
  char path[600];
  store_tile_path(path, sizeof(path), dir, key);

  FILE* f = fopen(path, "rb");
  if (f == NULL) {
    return NULL;
  }

  int w, h, format;
  if (fread(&w, sizeof(int), 1, f) != 1 || fread(&h, sizeof(int), 1, f) != 1 ||
      fread(&format, sizeof(int), 1, f) != 1 ||
      (format != CAIRO_FORMAT_RGB24 && format != CAIRO_FORMAT_ARGB32) || w < 1 || h < 1 ||
      w > MAX_TILE_SIDE || h > MAX_TILE_SIDE) {
    fclose(f);
    return NULL;
  }

  cairo_surface_t* tile = cairo_image_surface_create((cairo_format_t)format, w, h);
  if (cairo_surface_status(tile) != CAIRO_STATUS_SUCCESS) {
    cairo_surface_destroy(tile);
    fclose(f);
    return NULL;
  }

  unsigned char* data = cairo_image_surface_get_data(tile);
  int stride = cairo_image_surface_get_stride(tile);
  for (int y = 0; y < h; ++y) {
    if (fread(data + y * stride, 4, w, f) != (size_t)w) {
      cairo_surface_destroy(tile);
      fclose(f);
      return NULL;
    }
  }
  fclose(f);

  cairo_surface_mark_dirty(tile);
  return tile;
}

void store_remove_owner(const char* dir, int owner) {
  char folder[512];
  snprintf(folder, sizeof(folder), "%s/%d", dir, owner);

  DIR* d = opendir(folder);
  if (d == NULL) {
    return;
  }

  struct dirent* entry;
  while ((entry = readdir(d)) != NULL) {
    if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
      continue;
    }
    char path[1024];
    snprintf(path, sizeof(path), "%s/%s", folder, entry->d_name);
    remove(path);
  }
  closedir(d);
  rmdir(folder);
}
