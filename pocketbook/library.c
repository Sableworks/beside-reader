#include "app.h"

#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

int cwd_is_root(void) {
  return strcmp(g.cwd, "/mnt/ext1") == 0 || strcmp(g.cwd, "/") == 0;
}

void library_parent(void) {
  char *slash = strrchr(g.cwd, '/');
  if (!slash || slash == g.cwd) {
    safe_copy(g.cwd, sizeof(g.cwd), "/mnt/ext1");
    return;
  }
  *slash = '\0';
  if (g.cwd[0] == '\0') safe_copy(g.cwd, sizeof(g.cwd), "/mnt/ext1");
}

const char *folder_label(void) {
  if (cwd_is_root()) return "Pamięć czytnika";
  const char *slash = strrchr(g.cwd, '/');
  return (slash && slash[1]) ? slash + 1 : g.cwd;
}

int sample_path(const char *path) {
  return path && (strcmp(path, "sample:en") == 0 || strcmp(path, "sample:de") == 0);
}

int book_available(const char *path) {
  return sample_path(path) || file_exists(path);
}

void free_items(void) {
  free(g.items);
  g.items = NULL;
  g.item_count = 0;
}

static void add_item(int kind, const char *label, const char *path) {
  BrowseItem *grown = (BrowseItem *)realloc(g.items, sizeof(BrowseItem) * (size_t)(g.item_count + 1));
  if (!grown) return;
  g.items = grown;
  g.items[g.item_count].kind = kind;
  safe_copy(g.items[g.item_count].label, sizeof(g.items[g.item_count].label), label);
  safe_copy(g.items[g.item_count].path, sizeof(g.items[g.item_count].path), path);
  g.item_count++;
}

static int ends_epub(const char *name) {
  size_t n = strlen(name);
  return n > 5 && strcasecmp(name + n - 5, ".epub") == 0;
}

static int cmp_item(const void *a, const void *b) {
  const BrowseItem *ia = (const BrowseItem *)a;
  const BrowseItem *ib = (const BrowseItem *)b;
  if (ia->kind != ib->kind) return ib->kind - ia->kind;
  return strcasecmp(ia->label, ib->label);
}

static int path_is_dir(const char *path) {
  struct stat st;
  memset(&st, 0, sizeof(st));
  if (stat(path, &st) == 0) return S_ISDIR(st.st_mode) ? 1 : 0;
  memset(&st, 0, sizeof(st));
  if (iv_stat(path, &st) == 0) return S_ISDIR(st.st_mode) ? 1 : 0;
  DIR *dir = opendir(path);
  if (dir) {
    closedir(dir);
    return 1;
  }
  dir = iv_opendir(path);
  if (dir) {
    iv_closedir(dir);
    return 1;
  }
  return 0;
}

static int skip_dir_name(const char *name) {
  if (!name || !name[0] || name[0] == '.') return 1;
  if (strcasecmp(name, "system") == 0) return 1;
  if (strcasecmp(name, "applications") == 0) return 1;
  if (strcasecmp(name, "beside-reader") == 0) return 1;
  if (strcasecmp(name, "photo") == 0) return 1;
  if (strcasecmp(name, "music") == 0) return 1;
  if (strcasecmp(name, "playlists") == 0) return 1;
  return 0;
}

static int item_has_path(const char *path) {
  for (int i = 0; i < g.item_count; i++) {
    if (strcmp(g.items[i].path, path) == 0) return 1;
  }
  return 0;
}

static DIR *open_dir_best(const char *path, int *used_iv) {
  DIR *dir = opendir(path);
  if (dir) {
    *used_iv = 0;
    return dir;
  }
  dir = iv_opendir(path);
  if (dir) {
    *used_iv = 1;
    return dir;
  }
  *used_iv = 0;
  return NULL;
}

static void close_dir_best(DIR *dir, int used_iv) {
  if (!dir) return;
  if (used_iv) iv_closedir(dir);
  else closedir(dir);
}

static int dir_has_entries(const char *path, int use_iv) {
  DIR *dir = use_iv ? iv_opendir(path) : opendir(path);
  if (!dir) return 0;
  struct dirent *ent;
  int found = 0;
  while ((ent = use_iv ? iv_readdir(dir) : readdir(dir)) != NULL) {
    if (!ent->d_name[0] || ent->d_name[0] == '.') continue;
    found = 1;
    break;
  }
  close_dir_best(dir, use_iv);
  return found;
}

static int choose_dir_api(const char *path, int *used_iv) {
  if (dir_has_entries(path, 0)) {
    *used_iv = 0;
    return 1;
  }
  if (dir_has_entries(path, 1)) {
    *used_iv = 1;
    return 1;
  }
  DIR *probe = open_dir_best(path, used_iv);
  if (!probe) return 0;
  close_dir_best(probe, *used_iv);
  return 1;
}

static void clean_label(char *out, size_t cap, const char *name) {
  size_t o = 0;
  if (!cap) return;
  out[0] = '\0';
  if (!name) return;
  for (const unsigned char *p = (const unsigned char *)name; *p && o + 1 < cap; p++) {
    if (*p < 32) continue;
    out[o++] = (char)*p;
  }
  out[o] = '\0';
}

static void add_epub_item(const char *path, const char *name) {
  if (g.item_count >= 420 || item_has_path(path)) return;
  char label[256];
  clean_label(label, sizeof(label), name);
  add_item(2, label, path);
}

static void collect_epubs(const char *dirpath, int depth) {
  if (depth > 5 || g.item_count >= 420) return;
  int used_iv = 0;
  if (!choose_dir_api(dirpath, &used_iv)) return;
  DIR *dir = used_iv ? iv_opendir(dirpath) : opendir(dirpath);
  if (!dir) return;
  struct dirent *ent;
  while ((ent = used_iv ? iv_readdir(dir) : readdir(dir)) != NULL) {
    if (!ent->d_name[0] || ent->d_name[0] == '.') continue;
    char path[768];
    int n = snprintf(path, sizeof(path), "%s/%s", dirpath, ent->d_name);
    if (n <= 0 || n >= (int)sizeof(path)) continue;
    if (ends_epub(ent->d_name)) {
      add_epub_item(path, ent->d_name);
      continue;
    }
    if (skip_dir_name(ent->d_name)) continue;
#ifdef DT_DIR
    if (ent->d_type == DT_REG) continue;
    if (ent->d_type == DT_DIR) {
      collect_epubs(path, depth + 1);
      continue;
    }
#endif
    if (path_is_dir(path)) collect_epubs(path, depth + 1);
  }
  close_dir_best(dir, used_iv);
}

static void add_child_folders(const char *dirpath) {
  int used_iv = 0;
  if (!choose_dir_api(dirpath, &used_iv)) {
    g.lib_open_failed = 1;
    return;
  }
  DIR *dir = used_iv ? iv_opendir(dirpath) : opendir(dirpath);
  if (!dir) {
    g.lib_open_failed = 1;
    return;
  }
  struct dirent *ent;
  while ((ent = used_iv ? iv_readdir(dir) : readdir(dir)) != NULL) {
    if (!ent->d_name[0] || ent->d_name[0] == '.') continue;
    if (skip_dir_name(ent->d_name) || ends_epub(ent->d_name)) continue;
    char path[768];
    char label[256];
    int n = snprintf(path, sizeof(path), "%s/%s", dirpath, ent->d_name);
    if (n <= 0 || n >= (int)sizeof(path)) continue;
#ifdef DT_DIR
    if (ent->d_type == DT_REG) continue;
    if (ent->d_type != DT_DIR && !path_is_dir(path)) continue;
#else
    if (!path_is_dir(path)) continue;
#endif
    clean_label(label, sizeof(label), ent->d_name);
    if (!item_has_path(path)) add_item(1, label, path);
  }
  close_dir_best(dir, used_iv);
}

void scan_library(void) {
  free_items();
  g.item_scroll = 0;
  g.lib_open_failed = 0;
  if (strcmp(g.lang, "de") == 0) add_item(3, "Przykład: Der gläserne Schlüssel", "sample:de");
  else add_item(3, "Przykład: The Glass Key", "sample:en");
  if (!cwd_is_root()) add_item(0, "Wstecz", "");

  collect_epubs(g.cwd, 0);
  if (cwd_is_root()) {
    collect_epubs("/mnt/ext2", 0);
  }
  add_child_folders(g.cwd);
  if (cwd_is_root() && path_is_dir("/mnt/ext2") && !item_has_path("/mnt/ext2")) {
    add_item(1, "Karta SD", "/mnt/ext2");
  }

  if (g.item_count > 1) {
    int start = 0;
    if (g.items[0].kind == 3) start++;
    if (start < g.item_count && g.items[start].kind == 0) start++;
    if (g.item_count - start > 1) {
      qsort(g.items + start, (size_t)(g.item_count - start), sizeof(BrowseItem), cmp_item);
    }
  }
}
