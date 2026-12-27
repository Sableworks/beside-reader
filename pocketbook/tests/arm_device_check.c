#include "../analyze.h"
#include "../epub.h"
#include "../lexicon.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <time.h>

static unsigned char *slurp(const char *path, size_t *size) {
  FILE *f = fopen(path, "rb");
  if (!f) return NULL;
  fseek(f, 0, SEEK_END);
  long n = ftell(f);
  fseek(f, 0, SEEK_SET);
  if (n <= 0) {
    fclose(f);
    return NULL;
  }
  unsigned char *buf = (unsigned char *)malloc((size_t)n);
  if (!buf || fread(buf, 1, (size_t)n, f) != (size_t)n) {
    free(buf);
    fclose(f);
    return NULL;
  }
  fclose(f);
  *size = (size_t)n;
  return buf;
}

static long max_rss_kb(void) {
  struct rusage ru;
  getrusage(RUSAGE_SELF, &ru);
  return ru.ru_maxrss;
}

static int load_lex(Lexicon *lex, const char *path) {
  size_t sz = 0;
  unsigned char *buf = slurp(path, &sz);
  if (!buf) {
    printf("FAIL read %s\n", path);
    return 0;
  }
  clock_t t0 = clock();
  int ok = lexicon_load_mem(lex, buf, sz);
  free(buf);
  printf("%s lexicon %s %.2fs words=%d phrases=%d rss=%ldkB\n", ok ? "PASS" : "FAIL", path,
         (double)(clock() - t0) / CLOCKS_PER_SEC, lex->word_count, lex->phrase_count, max_rss_kb());
  return ok;
}

int main(int argc, char **argv) {
  if (argc < 4) {
    fprintf(stderr, "usage: %s en.brl de.brl lang:book.epub...\n", argv[0]);
    return 2;
  }
  printf("pointer=%zu long=%zu LexEntry=%zu\n", sizeof(void *), sizeof(long), sizeof(LexEntry));
  Lexicon en, de;
  if (!load_lex(&en, argv[1])) return 1;
  if (!load_lex(&de, argv[2])) return 1;

  char lemma[128];
  const LexEntry *said = lexicon_lookup(&en, "said", lemma, sizeof(lemma));
  if (!said || strcmp(lemma, "say") != 0) {
    printf("FAIL said -> say\n");
    return 1;
  }
  printf("PASS said -> say\n");

  int failures = 0;
  for (int i = 3; i < argc; i++) {
    const char *arg = argv[i];
    const char *colon = strchr(arg, ':');
    if (!colon) continue;
    char lang[4] = { 0 };
    memcpy(lang, arg, (size_t)(colon - arg) < 3 ? (size_t)(colon - arg) : 3);
    const char *path = colon + 1;
    size_t sz = 0;
    unsigned char *buf = slurp(path, &sz);
    if (!buf) {
      printf("FAIL read %s\n", path);
      failures++;
      continue;
    }
    Book book;
    char err[160] = { 0 };
    clock_t t0 = clock();
    if (!epub_load_mem(buf, sz, &book, err, sizeof(err))) {
      printf("FAIL epub %s: %s\n", path, err);
      free(buf);
      failures++;
      continue;
    }
    free(buf);
    const Lexicon *lex = strcmp(lang, "de") == 0 ? &de : &en;
    if (!analyze_book(&book, lex, lang, "B2")) {
      printf("FAIL analyze %s\n", path);
      book_free(&book);
      failures++;
      continue;
    }
    int hard = 0, glossed = 0, pieces = 0;
    for (int c = 0; c < book.count; c++) {
      for (int b = 0; b < book.chapters[c].count; b++) {
        for (int p = 0; p < book.chapters[c].blocks[b].count; p++) {
          Piece *piece = &book.chapters[c].blocks[b].pieces[p];
          pieces++;
          if (piece->hard) hard++;
          if (piece->gloss) glossed++;
        }
      }
    }
    int ok = hard > 0 && book.count >= 2;
    printf("%s book %s chapters=%d pieces=%d hard=%d gloss=%d %.2fs rss=%ldkB\n",
           ok ? "PASS" : "FAIL", path, book.count, pieces, hard, glossed,
           (double)(clock() - t0) / CLOCKS_PER_SEC, max_rss_kb());
    if (!ok) failures++;
    book_free(&book);
  }
  lexicon_free(&en);
  lexicon_free(&de);
  printf("%s %d failures\n", failures ? "FAIL" : "PASS", failures);
  return failures ? 1 : 0;
}
