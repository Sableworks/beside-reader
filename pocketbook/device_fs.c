#include "app.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

void safe_copy(char *dst, size_t cap, const char *src) {
  if (!dst || cap == 0) return;
  snprintf(dst, cap, "%s", src ? src : "");
}

int file_exists(const char *path) {
  struct stat st;
  if (iv_stat(path, &st) == 0) return 1;
  return stat(path, &st) == 0;
}

FILE *open_device_file(const char *path, const char *mode, int *iv) {
  FILE *f = iv_fopen(path, mode);
  if (f) {
    if (iv) *iv = 1;
    return f;
  }
  if (iv) *iv = 0;
  return fopen(path, mode);
}

void close_file(FILE *f, int iv) {
  if (!f) return;
  if (iv) iv_fclose(f);
  else fclose(f);
}

static size_t file_size_of(const char *path) {
  struct stat st;
  memset(&st, 0, sizeof(st));
  if (iv_stat(path, &st) == 0 && st.st_size > 0) return (size_t)st.st_size;
  memset(&st, 0, sizeof(st));
  if (stat(path, &st) == 0 && st.st_size > 0) return (size_t)st.st_size;
  return 0;
}

static unsigned char *read_all_with(const char *path, int iv, size_t *out_size) {
  FILE *f = iv ? iv_fopen(path, "rb") : fopen(path, "rb");
  if (!f) return NULL;
  size_t sz = file_size_of(path);
  if (sz > 40 * 1024 * 1024) {
    close_file(f, iv);
    return NULL;
  }
  size_t cap = sz ? sz : 65536;
  unsigned char *buf = (unsigned char *)malloc(cap);
  if (!buf) {
    close_file(f, iv);
    return NULL;
  }
  size_t got = 0;
  while (sz == 0 || got < sz) {
    if (got == cap) {
      size_t next = cap * 2;
      if (next > 40 * 1024 * 1024) next = 40 * 1024 * 1024;
      if (next <= cap) break;
      unsigned char *grown = (unsigned char *)realloc(buf, next);
      if (!grown) break;
      buf = grown;
      cap = next;
    }
    size_t want = cap - got;
    if (sz && sz - got < want) want = sz - got;
    int n = iv ? iv_fread(buf + got, 1, (int)want, f) : (int)fread(buf + got, 1, want, f);
    if (n <= 0) break;
    got += (size_t)n;
  }
  close_file(f, iv);
  if (got == 0 || (sz && got != sz)) {
    free(buf);
    return NULL;
  }
  if (out_size) *out_size = got;
  return buf;
}

unsigned char *read_all(const char *path, size_t *out_size) {
  if (out_size) *out_size = 0;
  unsigned char *buf = read_all_with(path, 1, out_size);
  if (buf) return buf;
  return read_all_with(path, 0, out_size);
}

unsigned long long fnv64(const unsigned char *data, size_t size) {
  unsigned long long hash = 1469598103934665603ULL;
  for (size_t i = 0; i < size; i++) {
    hash ^= data[i];
    hash *= 1099511628211ULL;
  }
  return hash;
}

void find_data_dir(void) {
  const char *candidates[] = {
    "/mnt/ext1/beside-reader",
    "/mnt/ext1/applications/beside-reader",
    "/mnt/ext2/beside-reader",
    "beside-reader",
    "."
  };
  for (int i = 0; i < 5; i++) {
    char probe[640];
    snprintf(probe, sizeof(probe), "%s/en-pl.brl", candidates[i]);
    if (file_exists(probe)) {
      safe_copy(g.data_dir, sizeof(g.data_dir), candidates[i]);
      return;
    }
  }
  safe_copy(g.data_dir, sizeof(g.data_dir), "/mnt/ext1/beside-reader");
}

void save_prefs(void) {
  int iv = 0;
  FILE *f = open_device_file(PREFS_PATH, "w", &iv);
  if (!f) return;
  char buf[1024];
  int n = snprintf(buf, sizeof(buf),
                   "lang=%s\nlevel=%s\nfont=%d\nbook=%s\nchapter=%d\npage=%d\n",
                   g.lang, g.level, g.font_px,
                   g.book_ready ? g.book_path : g.last_book,
                   g.book_ready ? g.chapter : g.last_chapter,
                   g.book_ready ? g.page : g.last_page);
  if (n > 0) {
    if (iv) iv_fwrite(buf, 1, n, f);
    else fwrite(buf, 1, (size_t)n, f);
  }
  close_file(f, iv);
}

void load_prefs(void) {
  int iv = 0;
  FILE *f = open_device_file(PREFS_PATH, "r", &iv);
  if (!f) return;
  char line[800];
  while ((iv ? iv_fgets(line, sizeof(line), f) : fgets(line, sizeof(line), f)) != NULL) {
    if (strncmp(line, "lang=", 5) == 0) {
      safe_copy(g.lang, sizeof(g.lang), line + 5);
      g.lang[strcspn(g.lang, "\r\n")] = '\0';
    } else if (strncmp(line, "level=", 6) == 0) {
      safe_copy(g.level, sizeof(g.level), line + 6);
      g.level[strcspn(g.level, "\r\n")] = '\0';
    } else if (strncmp(line, "font=", 5) == 0) {
      int px = atoi(line + 5);
      if (px >= 22 && px <= 40) g.font_px = px;
    } else if (strncmp(line, "book=", 5) == 0) {
      safe_copy(g.last_book, sizeof(g.last_book), line + 5);
      g.last_book[strcspn(g.last_book, "\r\n")] = '\0';
    } else if (strncmp(line, "chapter=", 8) == 0) {
      g.last_chapter = atoi(line + 8);
    } else if (strncmp(line, "page=", 5) == 0) {
      g.last_page = atoi(line + 5);
    }
  }
  close_file(f, iv);
}

int ensure_lexicon(void) {
  if (g.lex_ready && strcmp(g.lex_lang, g.lang) == 0) return 1;
  if (g.lex_ready) {
    lexicon_free(&g.lex);
    g.lex_ready = 0;
  }
  find_data_dir();
  const char *dirs[] = {
    g.data_dir,
    "/mnt/ext1/beside-reader",
    "/mnt/ext1/applications/beside-reader",
    "/mnt/ext2/beside-reader"
  };
  unsigned char *buf = NULL;
  size_t sz = 0;
  for (int i = 0; i < 4 && !buf; i++) {
    char path[640];
    snprintf(path, sizeof(path), "%s/%s-pl.brl", dirs[i], strcmp(g.lang, "de") == 0 ? "de" : "en");
    buf = read_all(path, &sz);
    if (buf) safe_copy(g.data_dir, sizeof(g.data_dir), dirs[i]);
  }
  if (!buf) {
    safe_copy(g.status, sizeof(g.status), "Brak słownika. Skopiuj katalog beside-reader.");
    return 0;
  }
  int ok = lexicon_load_mem(&g.lex, buf, sz);
  free(buf);
  if (!ok) {
    safe_copy(g.status, sizeof(g.status), "Nie udało się wczytać słownika.");
    return 0;
  }
  g.lex_ready = 1;
  safe_copy(g.lex_lang, sizeof(g.lex_lang), g.lang);
  return 1;
}
