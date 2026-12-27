#include "app.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void cache_path(char *out, size_t cap) {
  snprintf(out, cap, "%s/%llx-%s-%s-v%d.bra", CACHE_DIR, g.book_hash, g.lang, g.level, ANALYSIS_VERSION);
}

static int write_str(FILE *f, int iv, const char *s) {
  unsigned len = (unsigned)strlen(s ? s : "");
  unsigned char hdr[2] = { (unsigned char)(len & 255), (unsigned char)((len >> 8) & 255) };
  if (iv) {
    if (iv_fwrite(hdr, 1, 2, f) != 2) return 0;
    if (len && iv_fwrite(s, 1, (int)len, f) != (int)len) return 0;
  } else {
    if (fwrite(hdr, 1, 2, f) != 2) return 0;
    if (len && fwrite(s, 1, len, f) != len) return 0;
  }
  return 1;
}

void drop_analysis(void) {
  analyze_end(g.analysis);
  g.analysis = NULL;
}

int ensure_chapter(int chapter) {
  if (!g.book_ready || chapter < 0 || chapter >= g.book.count) return 0;
  if (g.book.chapters[chapter].ready) return 1;
  if (!g.analysis || !g.lex_ready) return 0;
  ShowHourglass();
  int ok = analyze_chapter(&g.book, chapter, g.analysis, &g.lex, g.lang, g.level);
  HideHourglass();
  return ok;
}

void prefetch_timer(void);

void schedule_prefetch(void) {
  if (!g.book_ready || book_fully_analyzed(&g.book)) return;
  SetHardTimer("beside_prefetch", prefetch_timer, 250);
}

int save_analysis(void) {
  if (!book_fully_analyzed(&g.book)) return 0;
  iv_mkdir(CACHE_DIR, 0755);
  char path[640];
  cache_path(path, sizeof(path));
  int iv = 0;
  FILE *f = open_device_file(path, "wb", &iv);
  if (!f) return 0;
  const char magic[4] = { 'B', 'R', 'A', 'N' };
  if (iv) iv_fwrite(magic, 1, 4, f); else fwrite(magic, 1, 4, f);
  unsigned count = (unsigned)g.book.count;
  unsigned char hdr[4] = { (unsigned char)(count & 255), (unsigned char)((count >> 8) & 255),
                           (unsigned char)((count >> 16) & 255), (unsigned char)((count >> 24) & 255) };
  if (iv) iv_fwrite(hdr, 1, 4, f); else fwrite(hdr, 1, 4, f);
  write_str(f, iv, g.book.title);
  for (int c = 0; c < g.book.count; c++) {
    write_str(f, iv, g.book.chapters[c].title);
    unsigned bc = (unsigned)g.book.chapters[c].count;
    unsigned char bh[4] = { (unsigned char)(bc & 255), (unsigned char)((bc >> 8) & 255),
                            (unsigned char)((bc >> 16) & 255), (unsigned char)((bc >> 24) & 255) };
    if (iv) iv_fwrite(bh, 1, 4, f); else fwrite(bh, 1, 4, f);
    for (int b = 0; b < g.book.chapters[c].count; b++) {
      Block *block = &g.book.chapters[c].blocks[b];
      unsigned char meta[3] = { (unsigned char)block->heading, (unsigned char)(block->count & 255),
                                (unsigned char)((block->count >> 8) & 255) };
      if (iv) iv_fwrite(meta, 1, 3, f); else fwrite(meta, 1, 3, f);
      for (int p = 0; p < block->count; p++) {
        Piece *piece = &block->pieces[p];
        write_str(f, iv, piece->text);
        unsigned char flags[3] = { (unsigned char)piece->hard, (unsigned char)piece->gloss,
                                   (unsigned char)(piece->zipf & 255) };
        unsigned char ziphi = (unsigned char)((piece->zipf >> 8) & 255);
        if (iv) {
          iv_fwrite(flags, 1, 3, f);
          iv_fwrite(&ziphi, 1, 1, f);
        } else {
          fwrite(flags, 1, 3, f);
          fwrite(&ziphi, 1, 1, f);
        }
        write_str(f, iv, piece->lemma);
        write_str(f, iv, piece->meaning);
      }
    }
  }
  close_file(f, iv);
  return 1;
}

static int read_exact(FILE *f, int iv, void *buf, int n) {
  unsigned char *p = (unsigned char *)buf;
  int got = 0;
  while (got < n) {
    int r = iv ? iv_fread(p + got, 1, n - got, f) : (int)fread(p + got, 1, (size_t)(n - got), f);
    if (r <= 0) return 0;
    got += r;
  }
  return 1;
}

static char *read_str_file(FILE *f, int iv) {
  unsigned char hdr[2];
  if (!read_exact(f, iv, hdr, 2)) return NULL;
  unsigned len = (unsigned)hdr[0] | ((unsigned)hdr[1] << 8);
  char *s = (char *)malloc(len + 1);
  if (!s) return NULL;
  if (len && !read_exact(f, iv, s, (int)len)) {
    free(s);
    return NULL;
  }
  s[len] = '\0';
  return s;
}

int load_analysis(void) {
  char path[640];
  cache_path(path, sizeof(path));
  int iv = 0;
  FILE *f = open_device_file(path, "rb", &iv);
  if (!f) return 0;
  char magic[4];
  unsigned char hdr[4];
  if (!read_exact(f, iv, magic, 4) || memcmp(magic, "BRAN", 4) != 0 || !read_exact(f, iv, hdr, 4)) {
    close_file(f, iv);
    return 0;
  }
  int chapters = (int)(hdr[0] | (hdr[1] << 8) | (hdr[2] << 16) | (hdr[3] << 24));
  if (chapters <= 0 || chapters > 2000) {
    close_file(f, iv);
    return 0;
  }
  Book book;
  memset(&book, 0, sizeof(book));
  book.title = read_str_file(f, iv);
  book.chapters = (Chapter *)calloc((size_t)chapters, sizeof(Chapter));
  if (!book.title || !book.chapters) {
    close_file(f, iv);
    book_free(&book);
    return 0;
  }
  for (int c = 0; c < chapters; c++) {
    book.chapters[c].title = read_str_file(f, iv);
    unsigned char bh[4];
    if (!book.chapters[c].title || !read_exact(f, iv, bh, 4)) {
      close_file(f, iv);
      book.count = c;
      book_free(&book);
      return 0;
    }
    int blocks = (int)(bh[0] | (bh[1] << 8) | (bh[2] << 16) | (bh[3] << 24));
    if (blocks < 0 || blocks > 20000) {
      close_file(f, iv);
      book.count = c + 1;
      book_free(&book);
      return 0;
    }
    book.chapters[c].blocks = (Block *)calloc((size_t)(blocks ? blocks : 1), sizeof(Block));
    book.chapters[c].count = blocks;
    book.chapters[c].ready = 1;
    for (int b = 0; b < blocks; b++) {
      unsigned char meta[3];
      if (!read_exact(f, iv, meta, 3)) {
        close_file(f, iv);
        book.count = c + 1;
        book_free(&book);
        return 0;
      }
      int pieces = meta[1] | (meta[2] << 8);
      book.chapters[c].blocks[b].heading = meta[0];
      book.chapters[c].blocks[b].count = pieces;
      book.chapters[c].blocks[b].pieces = (Piece *)calloc((size_t)(pieces ? pieces : 1), sizeof(Piece));
      for (int p = 0; p < pieces; p++) {
        Piece *piece = &book.chapters[c].blocks[b].pieces[p];
        unsigned char flags[4];
        piece->text = read_str_file(f, iv);
        if (!piece->text || !read_exact(f, iv, flags, 4)) {
          close_file(f, iv);
          book.count = c + 1;
          book_free(&book);
          return 0;
        }
        piece->hard = flags[0];
        piece->gloss = flags[1];
        piece->zipf = (short)(flags[2] | (flags[3] << 8));
        piece->lemma = read_str_file(f, iv);
        piece->meaning = read_str_file(f, iv);
      }
    }
    book.count = c + 1;
  }
  close_file(f, iv);
  drop_analysis();
  if (g.book_ready) book_free(&g.book);
  g.book = book;
  g.book_ready = 1;
  return 1;
}

void prefetch_timer(void) {
  int next = -1;
  if (!g.book_ready) return;
  for (int c = g.chapter; c < g.book.count; c++) {
    if (!g.book.chapters[c].ready) {
      next = c;
      break;
    }
  }
  if (next < 0) {
    for (int c = 0; c < g.chapter; c++) {
      if (!g.book.chapters[c].ready) {
        next = c;
        break;
      }
    }
  }
  if (next < 0) {
    save_analysis();
    return;
  }
  if (g.analysis && g.lex_ready) analyze_chapter(&g.book, next, g.analysis, &g.lex, g.lang, g.level);
  if (book_fully_analyzed(&g.book)) save_analysis();
  else schedule_prefetch();
}
