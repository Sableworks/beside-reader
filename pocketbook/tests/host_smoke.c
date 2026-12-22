#include "../analyze.h"
#include "../epub.h"
#include "../lexicon.h"

#include <stdio.h>
#include <string.h>
#include <time.h>

static int fail(const char *msg) {
  fprintf(stderr, "FAIL %s\n", msg);
  return 1;
}

static int has_phrase(const Book *book, const char *needle) {
  for (int c = 0; c < book->count; c++) {
    for (int b = 0; b < book->chapters[c].count; b++) {
      for (int p = 0; p < book->chapters[c].blocks[b].count; p++) {
        Piece *piece = &book->chapters[c].blocks[b].pieces[p];
        if (piece->hard && piece->text && strstr(piece->text, needle)) return 1;
      }
    }
  }
  return 0;
}

int main(int argc, char **argv) {
  const char *en_path = argc > 1 ? argv[1] : "pocketbook/data/en-pl.brl";
  const char *epub_path = argc > 2 ? argv[2] : "samples/the-quiet-ledger.epub";
  Lexicon en;
  clock_t t0 = clock();
  if (!lexicon_load(&en, en_path)) return fail("load en");
  fprintf(stderr, "lexicon load %.2fs words=%d phrases=%d buckets=%d\n",
          (double)(clock() - t0) / CLOCKS_PER_SEC, en.word_count, en.phrase_count, en.bucket_count);

  char lemma[128];
  const LexEntry *said = lexicon_lookup(&en, "said", lemma, sizeof(lemma));
  if (!said || strcmp(lemma, "say") != 0) return fail("said should resolve to say");
  const LexEntry *clerk = lexicon_lookup(&en, "clerk", lemma, sizeof(lemma));
  if (!clerk || strcmp(lemma, "clerk") != 0) return fail("clerk should stay clerk");

  char *tokens[] = { "come", "to", "the", "rescue" };
  int plen = 0;
  const LexEntry *phrase = lexicon_phrase_at(&en, tokens, 4, 0, &plen);
  if (!phrase || plen != 4) return fail("come to the rescue phrase");
  char *inflected[] = { "came", "to", "the", "rescue" };
  plen = 0;
  phrase = lexicon_phrase_at(&en, inflected, 4, 0, &plen);
  if (!phrase || plen != 4) return fail("came to the rescue phrase");

#ifdef BESIDE_HOST_EPUB
  Book book;
  char err[160];
  t0 = clock();
  if (!epub_load(epub_path, &book, err, sizeof(err))) return fail(err);
  if (book.count < 3) return fail("expected 3 chapters");
  if (!analyze_book(&book, &en, "en", "B1")) return fail("analyze");
  fprintf(stderr, "epub+analyze %.2fs chapters=%d\n", (double)(clock() - t0) / CLOCKS_PER_SEC, book.count);

  int hard = 0, mara = 0;
  for (int c = 0; c < book.count; c++) {
    for (int b = 0; b < book.chapters[c].count; b++) {
      for (int p = 0; p < book.chapters[c].blocks[b].count; p++) {
        Piece *piece = &book.chapters[c].blocks[b].pieces[p];
        if (piece->hard) hard++;
        if (strcmp(piece->text, "Mara") == 0 && piece->hard) mara++;
      }
    }
  }
  int phrase_hit = has_phrase(&book, "come to the rescue") && has_phrase(&book, "came to the rescue");
  book_free(&book);
  if (hard < 8) return fail("too few hard words");
  if (mara) return fail("Mara should not be marked");
  if (!phrase_hit) return fail("phrase come to the rescue missing");
  printf("ok hard=%d phrase=1\n", hard);
#else
  (void)epub_path;
  (void)has_phrase;
  printf("ok lexicon said=%s clerk=%s phrase=%s\n", "say", "clerk", phrase->key);
#endif
  lexicon_free(&en);
  return 0;
}
