#ifndef BESIDE_ANALYZE_H
#define BESIDE_ANALYZE_H

#include "lexicon.h"

typedef struct {
  char *text;
  int hard;
  int gloss;
  char *lemma;
  char *meaning;
  short zipf;
} Piece;

typedef struct {
  int heading;
  Piece *pieces;
  int count;
} Block;

typedef struct {
  char *title;
  Block *blocks;
  int count;
  int ready;
} Chapter;

typedef struct {
  char *title;
  Chapter *chapters;
  int count;
} Book;

typedef struct AnalyzeState AnalyzeState;

void book_free(Book *book);
AnalyzeState *analyze_begin(Book *book, const char *lang);
int analyze_chapter(Book *book, int chapter, AnalyzeState *state, const Lexicon *lex, const char *lang, const char *level);
void analyze_end(AnalyzeState *state);
int book_fully_analyzed(const Book *book);
int analyze_book(Book *book, const Lexicon *lex, const char *lang, const char *level);

#endif
