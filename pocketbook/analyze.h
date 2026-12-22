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
} Chapter;

typedef struct {
  char *title;
  Chapter *chapters;
  int count;
} Book;

void book_free(Book *book);
int analyze_book(Book *book, const Lexicon *lex, const char *lang, const char *level);

#endif
