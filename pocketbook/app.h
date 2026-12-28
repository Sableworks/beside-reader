#ifndef BESIDE_APP_H
#define BESIDE_APP_H

#include "inkview.h"
#include "analyze.h"
#include "lexicon.h"

#include <stdio.h>

#define APP_NAME "Beside Reader"
#define COL_SPLASH 0xE7DFD0
#define SPLASH_TIMER "beside_splash"
#define SPLASH_BRAND_MS 1400
#define SPLASH_APP_MS 1600
#define TOP_H 72
#define FOOT_H 88
#define MARGIN 18
#define SAFE_TOP 56
#define GLOSS_W_RATIO 30
#define ANALYSIS_VERSION 2
#define CACHE_DIR "/mnt/ext1/system/beside"
#define PREFS_PATH "/mnt/ext1/system/beside.ini"

enum {
  SCR_SPLASH = 0,
  SCR_START,
  SCR_LIBRARY,
  SCR_READ,
  SCR_DICT
};

typedef struct {
  int x, y, w, h;
  int piece_block;
  int piece_index;
} Hit;

typedef struct {
  int block;
  int piece;
} PageStart;

typedef struct {
  int kind; /* 0 parent, 1 dir, 2 epub, 3 sample */
  char label[256];
  char path[768];
} BrowseItem;

typedef struct {
  int sw, sh;
  int screen;
  int splash_phase;
  int font_px;
  char lang[4];
  char level[4];
  char status[160];
  char data_dir[512];
  Lexicon lex;
  int lex_ready;
  char lex_lang[4];
  Book book;
  int book_ready;
  AnalyzeState *analysis;
  char book_path[768];
  unsigned long long book_hash;
  int chapter;
  int page;
  int page_count;
  PageStart *pages;
  Hit *hits;
  int hit_count;
  char dict_word[128];
  char dict_body[768];
  int dict_open;
  BrowseItem *items;
  int item_count;
  int item_scroll;
  char cwd[768];
  char last_book[768];
  int last_chapter;
  int last_page;
  int lib_open_failed;
  ifont *font_ui;
  ifont *font_ui_b;
  ifont *font_read;
  ifont *font_read_b;
  ifont *font_small;
  ifont *font_credit;
} App;

extern App g;

void safe_copy(char *dst, size_t cap, const char *src);
int file_exists(const char *path);
FILE *open_device_file(const char *path, const char *mode, int *iv);
void close_file(FILE *f, int iv);
unsigned char *read_all(const char *path, size_t *out_size);
unsigned long long fnv64(const unsigned char *data, size_t size);
void find_data_dir(void);
void save_prefs(void);
void load_prefs(void);
void launch_log(const char *msg);
void install_crash_log(void);
int ensure_lexicon(void);

int cwd_is_root(void);
void library_parent(void);
const char *folder_label(void);
void free_items(void);
void scan_library(void);
int sample_path(const char *path);
int book_available(const char *path);

void drop_analysis(void);
int ensure_chapter(int chapter);
void prefetch_timer(void);
void schedule_prefetch(void);
int save_analysis(void);
int load_analysis(void);

int ui_top(void);
int footer_y(void);
void draw_button(int x, int y, int w, int h, const char *label, int selected);
int hit_button(int x, int y, int bx, int by, int bw, int bh);

#endif
