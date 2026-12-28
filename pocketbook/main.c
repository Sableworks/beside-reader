#include "app.h"
#include "epub.h"
#include "sable_mark.h"
#include "app_logo.h"
#include "sample_books.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#ifndef KEY_HOME
#define KEY_HOME 0x1a
#endif

static struct {
  unsigned short width, height, depth, scanline;
  unsigned char data[SABLE_MARK_HEIGHT * SABLE_MARK_SCANLINE];
} sable_mark;

static struct {
  unsigned short width, height, depth, scanline;
  unsigned char data[APP_LOGO_HEIGHT * APP_LOGO_SCANLINE];
} app_logo;

App g;

static void draw_current(void);
static void splash_timer(void);

__attribute__((constructor)) static void beside_constructed(void) {
  install_crash_log();
  launch_log("constructor");
}

static void init_splash_logos(void) {
  launch_log("logo-copy");
  sable_mark.width = SABLE_MARK_W;
  sable_mark.height = SABLE_MARK_HEIGHT;
  sable_mark.depth = SABLE_MARK_DEPTH;
  sable_mark.scanline = SABLE_MARK_SCANLINE;
  memcpy(sable_mark.data, sable_mark_data, sizeof(sable_mark_data));
  app_logo.width = APP_LOGO_W;
  app_logo.height = APP_LOGO_HEIGHT;
  app_logo.depth = APP_LOGO_DEPTH;
  app_logo.scanline = APP_LOGO_SCANLINE;
  memcpy(app_logo.data, app_logo_data, sizeof(app_logo_data));
}

static void draw_centered_logo(const ibitmap *logo) {
  DrawBitmap((g.sw - logo->width) / 2, (g.sh - logo->height) / 2, logo);
}

static void draw_splash(void) {
  ClearScreen();
  SetPanelType(0);
  FillArea(0, 0, g.sw, g.sh, COL_SPLASH);
  if (g.splash_phase == 0) {
    draw_centered_logo((const ibitmap *)&sable_mark);
    if (g.font_credit) {
      SetFont(g.font_credit, DGRAY);
      const char *credit = "made by Mateusz Blumensztajn";
      DrawString((g.sw - StringWidth(credit)) / 2, g.sh - 56, credit);
    }
  } else {
    draw_centered_logo((const ibitmap *)&app_logo);
  }
  FullUpdate();
}

static void splash_finish(void) {
  if (g.screen != SCR_SPLASH) return;
  ClearTimer(splash_timer);
  SetPanelType(0);
  g.screen = SCR_START;
  draw_current();
}

static void splash_advance(void) {
  if (g.screen != SCR_SPLASH) return;
  if (g.splash_phase == 0) {
    g.splash_phase = 1;
    draw_splash();
    SetHardTimer(SPLASH_TIMER, splash_timer, SPLASH_APP_MS);
    return;
  }
  splash_finish();
}

static void splash_timer(void) { splash_advance(); }

void draw_button(int x, int y, int w, int h, const char *label, int selected) {
  FillArea(x, y, w, h, selected ? BLACK : WHITE);
  DrawRect(x, y, w, h, BLACK);
  SetFont(g.font_ui, selected ? WHITE : BLACK);
  DrawTextRect(x, y, w, h, label, ALIGN_CENTER | VALIGN_MIDDLE);
}

int hit_button(int x, int y, int bx, int by, int bw, int bh) {
  return x >= bx && x < bx + bw && y >= by && y < by + bh;
}

int ui_top(void) {
  int ph = PanelHeight();
  if (ph < SAFE_TOP) ph = SAFE_TOP;
  return ph;
}

int footer_y(void) {
  return g.sh - FOOT_H;
}

static void draw_start(void) {
  int top = ui_top();
  ClearScreen();
  FillArea(0, 0, g.sw, g.sh, WHITE);
  SetFont(g.font_small, DGRAY);
  DrawString(MARGIN, top + 8, "SABLEWORKS");
  SetFont(g.font_ui_b, BLACK);
  DrawString(MARGIN, top + 44, APP_NAME);
  SetFont(g.font_ui, BLACK);
  DrawTextRect(MARGIN, top + 100, g.sw - 2 * MARGIN, 80,
               "Wybierz język książki i poziom. Przykład pokazuje oznaczenia dla wybranego poziomu.",
               ALIGN_LEFT);

  SetFont(g.font_small, DGRAY);
  DrawString(MARGIN, top + 200, "Język książki");
  int bw = (g.sw - 2 * MARGIN - 16) / 2;
  draw_button(MARGIN, top + 232, bw, 64, "Angielski", strcmp(g.lang, "en") == 0);
  draw_button(MARGIN + bw + 16, top + 232, bw, 64, "Niemiecki", strcmp(g.lang, "de") == 0);

  SetFont(g.font_small, DGRAY);
  DrawString(MARGIN, top + 320, "Poziom");
  int lw = (g.sw - 2 * MARGIN - 36) / 4;
  const char *levels[] = { "B1", "B2", "C1", "C2" };
  for (int i = 0; i < 4; i++) {
    draw_button(MARGIN + i * (lw + 12), top + 352, lw, 64, levels[i], strcmp(g.level, levels[i]) == 0);
  }

  if (g.lang[0] && g.level[0]) {
    draw_button(MARGIN, top + 450, g.sw - 2 * MARGIN, 68, "Otwórz przykład", 1);
    draw_button(MARGIN, top + 532, g.sw - 2 * MARGIN, 68, "Otwórz bibliotekę", 0);
    if (g.last_book[0] && book_available(g.last_book)) {
      draw_button(MARGIN, top + 614, g.sw - 2 * MARGIN, 68, "Wróć do ostatniej książki", 0);
    }
  }
  if (g.status[0]) {
    SetFont(g.font_ui, DGRAY);
    DrawTextRect(MARGIN, top + 700, g.sw - 2 * MARGIN, 80, g.status, ALIGN_LEFT);
  } else if (!file_exists("/mnt/ext1/beside-reader/en-pl.brl") &&
             !file_exists("/mnt/ext1/applications/beside-reader/en-pl.brl")) {
    SetFont(g.font_small, DGRAY);
    DrawTextRect(MARGIN, top + 700, g.sw - 2 * MARGIN, 80,
                 "Skopiuj katalog beside-reader na czytnik, obok aplikacji.", ALIGN_LEFT);
  }
  FullUpdate();
}

static int library_top(void) {
  return ui_top() + 108;
}

static int library_rows(void) {
  int rows = (footer_y() - library_top()) / 64;
  return rows < 1 ? 1 : rows;
}

static void draw_library(void) {
  int top = ui_top();
  ClearScreen();
  FillArea(0, 0, g.sw, g.sh, WHITE);
  SetFont(g.font_ui_b, BLACK);
  DrawString(MARGIN, top + 8, "Biblioteka");
  SetFont(g.font_small, DGRAY);
  DrawString(MARGIN, top + 48, folder_label());
  int list_top = library_top();
  int row_h = 64;
  int rows = library_rows();
  int books = 0;
  int folders = 0;
  for (int i = 0; i < g.item_count; i++) {
    if (g.items[i].kind == 2) books++;
    if (g.items[i].kind == 1) folders++;
  }
  if (g.status[0]) {
    SetFont(g.font_small, DGRAY);
    DrawTextRect(MARGIN, top + 68, g.sw - 2 * MARGIN, 36, g.status, ALIGN_LEFT);
  } else if (g.lib_open_failed) {
    SetFont(g.font_small, DGRAY);
    DrawTextRect(MARGIN, top + 68, g.sw - 2 * MARGIN, 36,
                 "Nie można otworzyć folderu. Odłącz USB i spróbuj ponownie.",
                 ALIGN_LEFT);
  } else if (books == 0 && folders == 0) {
    SetFont(g.font_small, DGRAY);
    DrawTextRect(MARGIN, top + 68, g.sw - 2 * MARGIN, 36,
                 "Nie znaleziono plików EPUB. Odłącz USB i otwórz bibliotekę ponownie.",
                 ALIGN_LEFT);
  } else if (books == 0) {
    SetFont(g.font_small, DGRAY);
    DrawTextRect(MARGIN, top + 68, g.sw - 2 * MARGIN, 36,
                 "Książki są w folderach poniżej.",
                 ALIGN_LEFT);
  }
  for (int i = 0; i < rows; i++) {
    int idx = g.item_scroll + i;
    if (idx >= g.item_count) break;
    int y = list_top + i * row_h;
    DrawLine(MARGIN, y + row_h - 1, g.sw - MARGIN, y + row_h - 1, LGRAY);
    SetFont(g.items[idx].kind == 3 ? g.font_ui_b : g.font_ui, BLACK);
    DrawTextRect(MARGIN, y, g.sw - 2 * MARGIN - (g.items[idx].kind == 1 ? 36 : 0), row_h,
                 g.items[idx].label, ALIGN_LEFT | VALIGN_MIDDLE);
    if (g.items[idx].kind == 1) {
      DrawTextRect(g.sw - MARGIN - 36, y, 36, row_h, "›", ALIGN_CENTER | VALIGN_MIDDLE);
    }
  }
  int fy = footer_y() + 12;
  draw_button(MARGIN, fy, 150, 60, "Wstecz", 0);
  draw_button(MARGIN + 162, fy, 150, 60, "Start", 0);
  if (g.item_scroll > 0) draw_button(g.sw - MARGIN - 280, fy, 130, 60, "Wyżej", 0);
  if (g.item_scroll + rows < g.item_count) draw_button(g.sw - MARGIN - 140, fy, 140, 60, "Niżej", 0);
  FullUpdate();
}

static int text_width(void) {
  int gloss_w = g.sw * GLOSS_W_RATIO / 100;
  return g.sw - gloss_w - 3 * MARGIN;
}

static int line_height(void) {
  SetFont(g.font_read, BLACK);
  int h = TextRectHeight(text_width(), "Hg", 0);
  return h > 0 ? h + 8 : g.font_px + 10;
}

static int is_close_punct(const char *text) {
  if (!text || !text[0] || text[1]) {
    if (text && (unsigned char)text[0] == 0xE2) return 1; /* quotes, dashes, ellipsis */
    return 0;
  }
  return strchr(",.;:!?)]}%", text[0]) != NULL;
}

static int is_open_punct(const char *text) {
  if (!text || !text[0]) return 0;
  if (!text[1] && strchr("([{", text[0])) return 1;
  return (unsigned char)text[0] == 0xE2;
}

static int needs_glue(const char *prev, const char *next) {
  if (!prev || !prev[0] || !next || !next[0]) return 0;
  if (is_close_punct(next)) return 0;
  if (is_open_punct(prev) && !prev[1]) return 0;
  return 1;
}

static void ensure_page_cap(int need) {
  static int cap = 0;
  if (need <= cap && g.pages) return;
  int ncap = cap ? cap : 16;
  while (ncap < need) ncap *= 2;
  PageStart *grown = (PageStart *)realloc(g.pages, sizeof(PageStart) * (size_t)ncap);
  if (!grown) return;
  g.pages = grown;
  cap = ncap;
}

static void paginate_chapter(void) {
  g.page_count = 0;
  if (!g.book_ready) return;
  Chapter *ch = &g.book.chapters[g.chapter];
  int content_bottom = g.sh - FOOT_H - MARGIN;
  int lh = line_height();
  int width = text_width();
  int y = ui_top() + TOP_H + MARGIN;
  ensure_page_cap(1);
  if (!g.pages) return;
  g.pages[g.page_count++] = (PageStart){ 0, 0 };
  const char *prev = "";
  int x = 0;
  for (int b = 0; b < ch->count; b++) {
    Block *block = &ch->blocks[b];
    SetFont(block->heading ? g.font_read_b : g.font_read, BLACK);
    x = 0;
    prev = "";
    for (int p = 0; p < block->count; p++) {
      Piece *piece = &block->pieces[p];
      SetFont(piece->hard || block->heading ? g.font_read_b : g.font_read, BLACK);
      int glue = needs_glue(prev, piece->text) ? StringWidth(" ") : 0;
      int w = StringWidth(piece->text);
      if (x > 0 && x + glue + w > width) {
        y += lh;
        x = 0;
        glue = 0;
      }
      if (y + lh > content_bottom && !(g.pages[g.page_count - 1].block == b && g.pages[g.page_count - 1].piece == p)) {
        ensure_page_cap(g.page_count + 1);
        g.pages[g.page_count++] = (PageStart){ b, p };
        y = ui_top() + TOP_H + MARGIN;
        x = 0;
        glue = 0;
      }
      x += glue + w;
      prev = piece->text;
    }
    y += lh + (block->heading ? 10 : 12);
  }
  if (g.page >= g.page_count) g.page = g.page_count - 1;
  if (g.page < 0) g.page = 0;
}

static void add_hit(int x, int y, int w, int h, int block, int piece) {
  Hit *grown = (Hit *)realloc(g.hits, sizeof(Hit) * (size_t)(g.hit_count + 1));
  if (!grown) return;
  g.hits = grown;
  g.hits[g.hit_count].x = x;
  g.hits[g.hit_count].y = y;
  g.hits[g.hit_count].w = w;
  g.hits[g.hit_count].h = h;
  g.hits[g.hit_count].piece_block = block;
  g.hits[g.hit_count].piece_index = piece;
  g.hit_count++;
}

static void draw_reader(void) {
  ClearScreen();
  FillArea(0, 0, g.sw, g.sh, WHITE);
  paginate_chapter();
  Chapter *ch = &g.book.chapters[g.chapter];
  SetFont(g.font_small, DGRAY);
  DrawTextRect(MARGIN, ui_top() + 4, g.sw - 2 * MARGIN, 28, g.book.title, ALIGN_CENTER);
  DrawTextRect(MARGIN, ui_top() + 32, g.sw - 2 * MARGIN, 28, ch->title, ALIGN_CENTER);
  DrawLine(0, ui_top() + TOP_H - 2, g.sw, ui_top() + TOP_H - 2, BLACK);

  int gloss_w = g.sw * GLOSS_W_RATIO / 100;
  int text_x = MARGIN;
  int text_w = text_width();
  int gloss_x = g.sw - gloss_w - MARGIN;
  DrawLine(gloss_x - MARGIN / 2, ui_top() + TOP_H, gloss_x - MARGIN / 2, g.sh - FOOT_H, LGRAY);

  PageStart start = g.pages[g.page];
  PageStart end = (g.page + 1 < g.page_count) ? g.pages[g.page + 1] : (PageStart){ ch->count, 0 };
  int y = ui_top() + TOP_H + MARGIN;
  int lh = line_height();
  free(g.hits);
  g.hits = NULL;
  g.hit_count = 0;

  typedef struct { const char *word; const char *meaning; const char *lemma; short zipf; } Gloss;
  Gloss glosses[16];
  int gloss_n = 0;

  for (int b = start.block; b < ch->count && b <= end.block; b++) {
    if (b == end.block && end.piece == 0 && b != start.block) break;
    Block *block = &ch->blocks[b];
    int p0 = (b == start.block) ? start.piece : 0;
    int p1 = (b == end.block) ? end.piece : block->count;
    if (p0 >= block->count) continue;
    int x = text_x;
    const char *prev = "";
    for (int p = p0; p < p1 && p < block->count; p++) {
      Piece *piece = &block->pieces[p];
      SetFont(piece->hard || block->heading ? g.font_read_b : g.font_read, BLACK);
      int glue = needs_glue(prev, piece->text) ? StringWidth(" ") : 0;
      int w = StringWidth(piece->text);
      if (x > text_x && x + glue + w > text_x + text_w) {
        x = text_x;
        y += lh;
        glue = 0;
      }
      x += glue;
      DrawString(x, y, piece->text);
      if (piece->hard) {
        DrawLine(x, y + lh - 10, x + w, y + lh - 10, BLACK);
        add_hit(x, y, w, lh, b, p);
        if (piece->gloss && gloss_n < 16) {
          int dup = 0;
          for (int i = 0; i < gloss_n; i++) {
            if (glosses[i].lemma && piece->lemma && strcmp(glosses[i].lemma, piece->lemma) == 0) dup = 1;
          }
          if (!dup) {
            glosses[gloss_n].word = piece->text;
            glosses[gloss_n].meaning = piece->meaning;
            glosses[gloss_n].lemma = piece->lemma;
            glosses[gloss_n].zipf = piece->zipf;
            gloss_n++;
          }
        }
      }
      x += w;
      prev = piece->text;
    }
    y += lh + (block->heading ? 10 : 12);
  }

  for (int i = 0; i < gloss_n; i++) {
    for (int j = i + 1; j < gloss_n; j++) {
      if (glosses[j].zipf < glosses[i].zipf) {
        Gloss tmp = glosses[i];
        glosses[i] = glosses[j];
        glosses[j] = tmp;
      }
    }
  }
  int gloss_limit = (g.sh - ui_top() - TOP_H - FOOT_H - 2 * MARGIN) / 72;
  if (gloss_limit > 8) gloss_limit = 8;
  if (gloss_n > gloss_limit) gloss_n = gloss_limit;
  int gy = ui_top() + TOP_H + MARGIN;
  for (int i = 0; i < gloss_n; i++) {
    SetFont(g.font_small, BLACK);
    DrawTextRect(gloss_x, gy, gloss_w, 28, glosses[i].word, ALIGN_LEFT);
    SetFont(g.font_small, DGRAY);
    DrawTextRect(gloss_x, gy + 26, gloss_w, 42, glosses[i].meaning ? glosses[i].meaning : "", ALIGN_LEFT);
    gy += 72;
  }
  if (gloss_n == 0) {
    SetFont(g.font_small, DGRAY);
    DrawTextRect(gloss_x, ui_top() + TOP_H + MARGIN, gloss_w, 80, "Na tej stronie nie ma nowych podpowiedzi.", ALIGN_LEFT);
  }

  DrawLine(0, g.sh - FOOT_H, g.sw, g.sh - FOOT_H, BLACK);
  char label[96];
  snprintf(label, sizeof(label), "Dział %d/%d · %d/%d", g.chapter + 1, g.book.count, g.page + 1, g.page_count);
  int fy = footer_y() + 12;
  draw_button(MARGIN, fy, 130, 60, "Wstecz", 0);
  draw_button(MARGIN + 142, fy, 120, 60, "Start", 0);
  SetFont(g.font_ui, BLACK);
  DrawTextRect(MARGIN + 274, g.sh - FOOT_H, 70, FOOT_H, "A−", ALIGN_CENTER | VALIGN_MIDDLE);
  DrawTextRect(MARGIN + 344, g.sh - FOOT_H, g.sw - 2 * MARGIN - 430, FOOT_H, label, ALIGN_CENTER | VALIGN_MIDDLE);
  DrawTextRect(g.sw - MARGIN - 70, g.sh - FOOT_H, 70, FOOT_H, "A+", ALIGN_CENTER | VALIGN_MIDDLE);
  FullUpdate();
}

static void strip_html(char *out, size_t cap, const char *in) {
  size_t o = 0;
  int tag = 0;
  if (!cap) return;
  out[0] = '\0';
  if (!in) return;
  for (; *in && o + 1 < cap; in++) {
    if (*in == '<') { tag = 1; continue; }
    if (*in == '>') { tag = 0; continue; }
    if (tag) continue;
    if (*in == '\r') continue;
    if (*in == '\n') {
      if (o && out[o - 1] != ' ') out[o++] = ' ';
      continue;
    }
    out[o++] = *in;
  }
  out[o] = '\0';
}

static int contains_ci(const char *hay, const char *needle) {
  if (!hay || !needle || !needle[0]) return 0;
  size_t n = strlen(needle);
  for (const char *p = hay; *p; p++) {
    if (strncasecmp(p, needle, n) == 0) return 1;
  }
  return 0;
}

static void dict_try_system(const char *query) {
  char **list = EnumDictionaries();
  if (!list || !list[0]) return;
  const char *chosen = list[0];
  for (int i = 0; list[i] && list[i][0]; i++) {
    if (contains_ci(list[i], "pl") || contains_ci(list[i], "pol")) {
      chosen = list[i];
      break;
    }
  }
  if (!OpenDictionary(chosen)) return;
  g.dict_open = 1;
  char *head = NULL;
  char *trans = NULL;
  int ok = LookupWord(query, &head, &trans);
  if (!ok) ok = LookupWordExact(query, &head, &trans);
  if (ok && trans && trans[0]) {
    char plain[512];
    strip_html(plain, sizeof(plain), trans);
    if (plain[0]) {
      char merged[768];
      if (g.dict_body[0] && strcmp(g.dict_body, "Brak hasła.") != 0) {
        snprintf(merged, sizeof(merged), "%s\n\n%s", g.dict_body, plain);
      } else {
        snprintf(merged, sizeof(merged), "%s", plain);
      }
      safe_copy(g.dict_body, sizeof(g.dict_body), merged);
    }
  }
}

static void draw_dict(void) {
  draw_reader();
  int h = 260;
  int y = g.sh - FOOT_H - h;
  FillArea(0, y, g.sw, h, WHITE);
  DrawRect(0, y, g.sw, h, BLACK);
  SetFont(g.font_ui_b, BLACK);
  DrawString(MARGIN, y + 16, g.dict_word);
  SetFont(g.font_ui, BLACK);
  DrawTextRect(MARGIN, y + 60, g.sw - 2 * MARGIN, 180, g.dict_body, ALIGN_LEFT);
  PartialUpdate(0, y, g.sw, h);
}

static void draw_current(void) {
  if (g.screen == SCR_SPLASH) draw_splash();
  else if (g.screen == SCR_START) draw_start();
  else if (g.screen == SCR_LIBRARY) draw_library();
  else if (g.screen == SCR_DICT) draw_dict();
  else draw_reader();
}

static void open_fonts(void) {
  if (g.font_read) CloseFont(g.font_read);
  if (g.font_read_b) CloseFont(g.font_read_b);
  g.font_read = OpenFont(DEFAULTFONT, g.font_px, 1);
  g.font_read_b = OpenFont(DEFAULTFONTB, g.font_px, 1);
  if (!g.font_read_b) g.font_read_b = OpenFont(DEFAULTFONT, g.font_px, 1);
}

static int open_book_path(const char *path) {
  if (!g.lang[0] || !g.level[0]) {
    safe_copy(g.status, sizeof(g.status), "Najpierw wybierz język i poziom.");
    g.screen = SCR_START;
    draw_current();
    return 0;
  }
  ShowHourglass();
  if (!ensure_lexicon()) {
    HideHourglass();
    if (g.screen != SCR_LIBRARY) g.screen = SCR_START;
    draw_current();
    return 0;
  }
  size_t sz = 0;
  unsigned char *buf = NULL;
  int owned = 0;
  if (strcmp(path, "sample:en") == 0) {
    buf = (unsigned char *)SAMPLE_EN_EPUB;
    sz = SAMPLE_EN_EPUB_len;
  } else if (strcmp(path, "sample:de") == 0) {
    buf = (unsigned char *)SAMPLE_DE_EPUB;
    sz = SAMPLE_DE_EPUB_len;
  } else {
    buf = read_all(path, &sz);
    owned = 1;
  }
  if (!buf) {
    HideHourglass();
    safe_copy(g.status, sizeof(g.status), "Nie udało się odczytać książki.");
    draw_current();
    return 0;
  }
  g.book_hash = fnv64(buf, sz);
  char remembered[768];
  int remembered_chapter = g.last_chapter;
  int remembered_page = g.last_page;
  safe_copy(remembered, sizeof(remembered), g.last_book);
  if (load_analysis()) {
    if (owned) free(buf);
  } else {
    drop_analysis();
    if (g.book_ready) book_free(&g.book);
    g.book_ready = 0;
    char err[160];
    int ok = epub_load_mem(buf, sz, &g.book, err, sizeof(err));
    if (owned) free(buf);
    if (!ok) {
      HideHourglass();
      safe_copy(g.status, sizeof(g.status), err);
      g.screen = SCR_LIBRARY;
      draw_current();
      return 0;
    }
    g.analysis = analyze_begin(&g.book, g.lang);
    g.book_ready = 1;
    if (!g.analysis) {
      book_free(&g.book);
      g.book_ready = 0;
      HideHourglass();
      safe_copy(g.status, sizeof(g.status), "Brak pamięci.");
      g.screen = SCR_LIBRARY;
      draw_current();
      return 0;
    }
  }
  safe_copy(g.book_path, sizeof(g.book_path), path);
  safe_copy(g.last_book, sizeof(g.last_book), path);
  g.chapter = 0;
  g.page = 0;
  if (remembered[0] && strcmp(path, remembered) == 0) {
    if (remembered_chapter >= 0 && remembered_chapter < g.book.count) g.chapter = remembered_chapter;
    g.page = remembered_page < 0 ? 0 : remembered_page;
  }
  if (!ensure_chapter(g.chapter)) {
    HideHourglass();
    safe_copy(g.status, sizeof(g.status), "Nie udało się przygotować rozdziału.");
    g.screen = SCR_LIBRARY;
    draw_current();
    return 0;
  }
  g.screen = SCR_READ;
  HideHourglass();
  save_prefs();
  draw_current();
  schedule_prefetch();
  return 1;
}

static void turn_page(int dir) {
  if (!g.book_ready) return;
  if (!ensure_chapter(g.chapter)) return;
  paginate_chapter();
  if (dir > 0) {
    if (g.page + 1 < g.page_count) g.page++;
    else if (g.chapter + 1 < g.book.count) {
      if (!ensure_chapter(g.chapter + 1)) return;
      g.chapter++;
      g.page = 0;
    }
  } else {
    if (g.page > 0) g.page--;
    else if (g.chapter > 0) {
      if (!ensure_chapter(g.chapter - 1)) return;
      g.chapter--;
      g.page = 0;
      paginate_chapter();
      g.page = g.page_count - 1;
    }
  }
  g.screen = SCR_READ;
  save_prefs();
  draw_current();
  schedule_prefetch();
}

static void change_font(int delta) {
  int next = g.font_px + delta;
  if (next < 22 || next > 40) return;
  g.font_px = next;
  open_fonts();
  g.page = 0;
  save_prefs();
  draw_current();
}

static void open_hit(int x, int y) {
  for (int i = 0; i < g.hit_count; i++) {
    Hit *hit = &g.hits[i];
    if (x < hit->x || x >= hit->x + hit->w || y < hit->y || y >= hit->y + hit->h) continue;
    Piece *piece = &g.book.chapters[g.chapter].blocks[hit->piece_block].pieces[hit->piece_index];
    safe_copy(g.dict_word, sizeof(g.dict_word), piece->lemma ? piece->lemma : piece->text);
    safe_copy(g.dict_body, sizeof(g.dict_body), piece->meaning ? piece->meaning : "Brak hasła.");
    dict_try_system(piece->lemma ? piece->lemma : piece->text);
    g.screen = SCR_DICT;
    draw_current();
    return;
  }
}

static int main_handler(int type, int par1, int par2) {
  if (type == EVT_INIT) {
    install_crash_log();
    launch_log("init");
    memset(&g, 0, sizeof(g));
    g.sw = ScreenWidth();
    g.sh = ScreenHeight();
    launch_log("screen");
    g.font_px = 28;
    g.screen = SCR_SPLASH;
    load_prefs();
    launch_log("prefs");
    find_data_dir();
    launch_log("data");
    safe_copy(g.cwd, sizeof(g.cwd), "/mnt/ext1");
    init_splash_logos();
    launch_log("logos");
    g.font_ui = OpenFont(DEFAULTFONT, 26, 1);
    g.font_ui_b = OpenFont(DEFAULTFONTB, 32, 1);
    g.font_small = OpenFont(DEFAULTFONT, 20, 1);
    g.font_credit = OpenFont(DEFAULTFONT, 18, 1);
    if (!g.font_ui_b) g.font_ui_b = g.font_ui;
    open_fonts();
    launch_log("fonts");
    draw_splash();
    launch_log("splash");
    SetHardTimer(SPLASH_TIMER, splash_timer, SPLASH_BRAND_MS);
    return 0;
  }
  if (type == EVT_EXIT) {
    ClearTimer(splash_timer);
    ClearTimer(prefetch_timer);
    save_prefs();
    if (g.dict_open) CloseDictionary();
    drop_analysis();
    if (g.book_ready) book_free(&g.book);
    if (g.lex_ready) lexicon_free(&g.lex);
    free(g.pages);
    free(g.hits);
    free_items();
    return 0;
  }
  if (type == EVT_SHOW || type == EVT_REPAINT) {
    draw_current();
    return 0;
  }
  if (g.screen == SCR_SPLASH) {
    if (type == EVT_KEYPRESS && par1 == KEY_HOME) {
      CloseApp();
      return 0;
    }
    if (type == EVT_POINTERUP || type == EVT_KEYPRESS) splash_finish();
    return 0;
  }
  if (type == EVT_KEYPRESS) {
    if (par1 == KEY_HOME) {
      CloseApp();
      return 0;
    }
    if (par1 == KEY_BACK) {
      if (g.screen == SCR_DICT) g.screen = SCR_READ;
      else if (g.screen == SCR_READ) {
        save_prefs();
        g.screen = SCR_LIBRARY;
        scan_library();
      } else if (g.screen == SCR_LIBRARY) {
        if (!cwd_is_root()) {
          library_parent();
          scan_library();
        } else {
          g.screen = SCR_START;
        }
      }
      else CloseApp();
      draw_current();
      return 0;
    }
    if (g.screen == SCR_LIBRARY) {
      int rows = library_rows();
      if (par1 == KEY_NEXT || par1 == KEY_DOWN) {
        if (g.item_scroll + rows < g.item_count) g.item_scroll += rows;
      } else if (par1 == KEY_PREV || par1 == KEY_UP) {
        g.item_scroll -= rows;
        if (g.item_scroll < 0) g.item_scroll = 0;
      }
      draw_current();
      return 0;
    }
    if (g.screen == SCR_READ || g.screen == SCR_DICT) {
      if (par1 == KEY_NEXT || par1 == KEY_RIGHT || par1 == KEY_DOWN) turn_page(1);
      else if (par1 == KEY_PREV || par1 == KEY_LEFT || par1 == KEY_UP) turn_page(-1);
      return 0;
    }
  }
  if (type != EVT_POINTERUP) return 0;
  int x = par1, y = par2;
  if (g.screen == SCR_START) {
    int top = ui_top();
    int bw = (g.sw - 2 * MARGIN - 16) / 2;
    if (hit_button(x, y, MARGIN, top + 232, bw, 64)) safe_copy(g.lang, sizeof(g.lang), "en");
    else if (hit_button(x, y, MARGIN + bw + 16, top + 232, bw, 64)) safe_copy(g.lang, sizeof(g.lang), "de");
    int lw = (g.sw - 2 * MARGIN - 36) / 4;
    const char *levels[] = { "B1", "B2", "C1", "C2" };
    for (int i = 0; i < 4; i++) {
      if (hit_button(x, y, MARGIN + i * (lw + 12), top + 352, lw, 64)) safe_copy(g.level, sizeof(g.level), levels[i]);
    }
    if (g.lang[0] && g.level[0] && hit_button(x, y, MARGIN, top + 450, g.sw - 2 * MARGIN, 68)) {
      save_prefs();
      open_book_path(strcmp(g.lang, "de") == 0 ? "sample:de" : "sample:en");
      return 0;
    } else if (g.lang[0] && g.level[0] && hit_button(x, y, MARGIN, top + 532, g.sw - 2 * MARGIN, 68)) {
      save_prefs();
      scan_library();
      g.screen = SCR_LIBRARY;
    } else if (g.lang[0] && g.level[0] && g.last_book[0] &&
               hit_button(x, y, MARGIN, top + 614, g.sw - 2 * MARGIN, 68)) {
      char remembered[768];
      safe_copy(remembered, sizeof(remembered), g.last_book);
      save_prefs();
      open_book_path(remembered);
      return 0;
    } else {
      save_prefs();
    }
    g.status[0] = '\0';
    draw_current();
    return 0;
  }
  if (g.screen == SCR_LIBRARY) {
    int fy = footer_y() + 12;
    if (hit_button(x, y, MARGIN, fy, 150, 60)) {
      if (!cwd_is_root()) {
        library_parent();
        scan_library();
      } else {
        g.screen = SCR_START;
      }
      draw_current();
      return 0;
    }
    if (hit_button(x, y, MARGIN + 162, fy, 150, 60)) {
      g.screen = SCR_START;
      draw_current();
      return 0;
    }
    int rows = library_rows();
    if (hit_button(x, y, g.sw - MARGIN - 280, fy, 130, 60) && g.item_scroll > 0) {
      g.item_scroll -= rows;
      if (g.item_scroll < 0) g.item_scroll = 0;
      draw_current();
      return 0;
    }
    if (hit_button(x, y, g.sw - MARGIN - 140, fy, 140, 60) && g.item_scroll + rows < g.item_count) {
      g.item_scroll += rows;
      draw_current();
      return 0;
    }
    int top = library_top(), row_h = 64;
    int row = (y - top) / row_h;
    int idx = g.item_scroll + row;
    if (y >= top && y < footer_y() && idx >= 0 && idx < g.item_count) {
      BrowseItem *item = &g.items[idx];
      if (item->kind == 0) {
        library_parent();
        scan_library();
      } else if (item->kind == 1) {
        safe_copy(g.cwd, sizeof(g.cwd), item->path);
        scan_library();
      } else {
        g.status[0] = '\0';
        open_book_path(item->path);
        return 0;
      }
      g.status[0] = '\0';
      draw_current();
    }
    return 0;
  }
  if (g.screen == SCR_DICT) {
    g.screen = SCR_READ;
    draw_current();
    return 0;
  }
  if (g.screen == SCR_READ) {
    if (y >= g.sh - FOOT_H) {
      int fy = footer_y() + 12;
      if (hit_button(x, y, MARGIN, fy, 130, 60)) {
        save_prefs();
        g.screen = SCR_LIBRARY;
        scan_library();
        draw_current();
        return 0;
      }
      if (hit_button(x, y, MARGIN + 142, fy, 120, 60)) {
        save_prefs();
        g.screen = SCR_START;
        draw_current();
        return 0;
      }
      if (hit_button(x, y, MARGIN + 274, g.sh - FOOT_H, 70, FOOT_H)) change_font(-2);
      else if (hit_button(x, y, g.sw - MARGIN - 70, g.sh - FOOT_H, 70, FOOT_H)) change_font(2);
      return 0;
    }
    open_hit(x, y);
    if (g.screen == SCR_DICT) return 0;
    if (x < g.sw / 3) turn_page(-1);
    else if (x > (g.sw * 2) / 3) turn_page(1);
  }
  return 0;
}

int main(int argc, char **argv) {
  (void)argc;
  (void)argv;
  InkViewMain(main_handler);
  return 0;
}
