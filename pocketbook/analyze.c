#include "analyze.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

static char *xstrdup(const char *s) {
  size_t n = strlen(s ? s : "");
  char *out = (char *)malloc(n + 1);
  if (!out) return NULL;
  memcpy(out, s ? s : "", n + 1);
  return out;
}

static int utf8_len(unsigned char c) {
  if (c < 0x80) return 1;
  if ((c & 0xE0) == 0xC0) return 2;
  if ((c & 0xF0) == 0xE0) return 3;
  if ((c & 0xF8) == 0xF0) return 4;
  return 1;
}

static int is_letter_byte(unsigned char c) {
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c >= 0x80;
}

static char **tokenize(const char *text, int *count_out) {
  int cap = 32, count = 0;
  char **tokens = (char **)malloc(sizeof(char *) * (size_t)cap);
  if (!tokens) return NULL;
  const unsigned char *p = (const unsigned char *)(text ? text : "");
  while (*p) {
    while (*p && (*p == ' ' || *p == '\n' || *p == '\t' || *p == '\r')) p++;
    if (!*p) break;
    const unsigned char *start = p;
    if (is_letter_byte(*p)) {
      while (*p) {
        if (is_letter_byte(*p)) {
          p += utf8_len(*p);
          continue;
        }
        if ((*p == '\'' || *p == 0xE2) && p[1]) {
          /* Keep ASCII apostrophe and UTF-8 right quote inside a word. */
          if (*p == '\'') {
            p++;
            continue;
          }
          if (p[0] == 0xE2 && p[1] == 0x80 && p[2] == 0x99) {
            p += 3;
            continue;
          }
        }
        break;
      }
    } else if (*p >= '0' && *p <= '9') {
      while (*p >= '0' && *p <= '9') p++;
    } else {
      p += utf8_len(*p);
    }
    int len = (int)(p - start);
    char *tok = (char *)malloc((size_t)len + 1);
    if (!tok) break;
    memcpy(tok, start, (size_t)len);
    tok[len] = '\0';
    if (count >= cap) {
      cap *= 2;
      char **grown = (char **)realloc(tokens, sizeof(char *) * (size_t)cap);
      if (!grown) {
        free(tok);
        break;
      }
      tokens = grown;
    }
    tokens[count++] = tok;
  }
  *count_out = count;
  return tokens;
}

static void free_tokens(char **tokens, int count) {
  for (int i = 0; i < count; i++) free(tokens[i]);
  free(tokens);
}

static int starts_upper_name(const char *token) {
  if (!token || !token[0]) return 0;
  const unsigned char *p = (const unsigned char *)token;
  if (*p >= 'A' && *p <= 'Z') {
    p++;
  } else if (p[0] == 0xC3 && p[1] >= 0x80 && p[1] <= 0x9E && p[1] != 0x97) {
    p += 2;
  } else {
    return 0;
  }
  if (!*p) return 0;
  while (*p) {
    if (*p == '\'' || (p[0] == 0xE2 && p[1] == 0x80 && p[2] == 0x99)) break;
    if (*p >= 'A' && *p <= 'Z') return 0;
    if (p[0] == 0xC3 && p[1] >= 0x80 && p[1] <= 0x9E && p[1] != 0x97) return 0;
    if (!((*p >= 'a' && *p <= 'z') || *p >= 0x80)) return 0;
    p += utf8_len(*p);
  }
  return 1;
}

static void bare_name(const char *token, char *out, int cap) {
  snprintf(out, (size_t)cap, "%s", token ? token : "");
  size_t n = strlen(out);
  if (n >= 2 && out[n - 2] == '\'' && out[n - 1] == 's') out[n - 2] = '\0';
  if (n >= 4 && (unsigned char)out[n - 4] == 0xE2 && (unsigned char)out[n - 3] == 0x80 &&
      (unsigned char)out[n - 2] == 0x99 && out[n - 1] == 's') {
    out[n - 4] = '\0';
  }
}

static int name_gloss(const char *gloss) {
  if (!gloss) return 0;
  if (strncasecmp(gloss, "nazwa", 5) == 0) return 1;
  if (strncasecmp(gloss, "imię", 5) == 0 || strncasecmp(gloss, "imie", 4) == 0) return 1;
  if (strncasecmp(gloss, "nazwisko", 8) == 0) return 1;
  return strstr(gloss, "imię") != NULL;
}

typedef struct {
  char **items;
  int count;
  int cap;
} NameSet;

static int name_has(const NameSet *set, const char *name) {
  for (int i = 0; i < set->count; i++) {
    if (strcmp(set->items[i], name) == 0) return 1;
  }
  return 0;
}

static void name_add(NameSet *set, const char *name) {
  if (!name || !name[0] || name_has(set, name)) return;
  if (set->count >= set->cap) {
    int ncap = set->cap ? set->cap * 2 : 16;
    char **grown = (char **)realloc(set->items, sizeof(char *) * (size_t)ncap);
    if (!grown) return;
    set->items = grown;
    set->cap = ncap;
  }
  set->items[set->count++] = xstrdup(name);
}

static void collect_names(const Book *book, const char *lang, NameSet *set) {
  for (int c = 0; c < book->count; c++) {
    for (int b = 0; b < book->chapters[c].count; b++) {
      int n = 0;
      if (book->chapters[c].blocks[b].count < 1 || !book->chapters[c].blocks[b].pieces) continue;
      char **tokens = tokenize(book->chapters[c].blocks[b].pieces[0].text, &n);
      /* Blocks store raw text only before analysis; after load, pieces[0].text holds the paragraph. */
      if (!tokens) continue;
      for (int i = 0; i < n; i++) {
        const char *prev = i ? tokens[i - 1] : "";
        int sentence_start = i == 0 || strcmp(prev, ".") == 0 || strcmp(prev, "!") == 0 || strcmp(prev, "?") == 0;
        if (!starts_upper_name(tokens[i])) continue;
        char bare[96];
        bare_name(tokens[i], bare, sizeof(bare));
        if (strcmp(lang, "en") == 0 && !sentence_start) name_add(set, bare);
        if (strcmp(lang, "de") == 0 && i > 0 && starts_upper_name(prev) && !sentence_start) name_add(set, bare);
      }
      free_tokens(tokens, n);
    }
  }
}

static int seen_has(char **seen, int count, const char *lemma) {
  for (int i = 0; i < count; i++) if (strcmp(seen[i], lemma) == 0) return 1;
  return 0;
}

static int german_separable(const Lexicon *lex, char **tokens, int count, int index, const LexEntry **entry_out, char *lemma, int lemma_cap) {
  static const char *prefs[] = { "ab", "an", "auf", "aus", "bei", "ein", "mit", "nach", "vor", "zu", "zurück", "fest", "her", "hin" };
  if (!tokens[index] || !tokens[index][0]) return 0;
  for (const unsigned char *p = (const unsigned char *)tokens[index]; *p; p++) {
    if (*p < 0x80 && !((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z'))) return 0;
  }
  for (int j = index + 1; j < count && j < index + 8; j++) {
    int known = 0;
    for (int p = 0; p < 14; p++) if (strcasecmp(tokens[j], prefs[p]) == 0) known = 1;
    if (!known) continue;
    const char *next = (j + 1 < count) ? tokens[j + 1] : "";
    if (next[0] && strcmp(next, ",") != 0 && strcmp(next, ".") != 0 && strcmp(next, ";") != 0 &&
        strcmp(next, ":") != 0 && strcmp(next, "!") != 0 && strcmp(next, "?") != 0) {
      continue;
    }
    char joined[160];
    char verb[96];
    lexicon_lower(tokens[index], verb, sizeof(verb));
    snprintf(joined, sizeof(joined), "%s%s", tokens[j], verb);
    const LexEntry *hit = lexicon_lookup(lex, joined, lemma, lemma_cap);
    if (!hit) {
      snprintf(joined, sizeof(joined), "%s%s", verb, tokens[j]);
      hit = lexicon_lookup(lex, joined, lemma, lemma_cap);
    }
    if (hit) {
      *entry_out = hit;
      return 1;
    }
  }
  return 0;
}

static int push_piece(Block *block, const char *text, int hard, int gloss, const char *lemma, const char *meaning, short zipf) {
  Piece *grown = (Piece *)realloc(block->pieces, sizeof(Piece) * (size_t)(block->count + 1));
  if (!grown) return 0;
  block->pieces = grown;
  Piece *piece = &block->pieces[block->count++];
  memset(piece, 0, sizeof(*piece));
  piece->text = xstrdup(text);
  piece->hard = hard;
  piece->gloss = gloss;
  piece->lemma = lemma ? xstrdup(lemma) : NULL;
  piece->meaning = meaning ? xstrdup(meaning) : NULL;
  piece->zipf = zipf;
  return piece->text != NULL;
}

void book_free(Book *book) {
  if (!book) return;
  for (int c = 0; c < book->count; c++) {
    for (int b = 0; b < book->chapters[c].count; b++) {
      for (int p = 0; p < book->chapters[c].blocks[b].count; p++) {
        free(book->chapters[c].blocks[b].pieces[p].text);
        free(book->chapters[c].blocks[b].pieces[p].lemma);
        free(book->chapters[c].blocks[b].pieces[p].meaning);
      }
      free(book->chapters[c].blocks[b].pieces);
    }
    free(book->chapters[c].blocks);
    free(book->chapters[c].title);
  }
  free(book->chapters);
  free(book->title);
  memset(book, 0, sizeof(*book));
}

int analyze_book(Book *book, const Lexicon *lex, const char *lang, const char *level) {
  NameSet names = {0};
  collect_names(book, lang, &names);
  for (int c = 0; c < book->count; c++) {
    char **seen = NULL;
    int seen_n = 0, seen_cap = 0;
    for (int b = 0; b < book->chapters[c].count; b++) {
      Block *block = &book->chapters[c].blocks[b];
      const char *raw = (block->count > 0 && block->pieces) ? block->pieces[0].text : "";
      int n = 0;
      char **tokens = tokenize(raw, &n);
      free(block->pieces[0].text);
      free(block->pieces);
      block->pieces = NULL;
      block->count = 0;
      if (!tokens) continue;
      for (int i = 0; i < n; i++) {
        int plen = 0;
        const LexEntry *phrase = lexicon_phrase_at(lex, tokens, n, i, &plen);
        if (phrase && lexicon_is_hard(phrase, level)) {
          char surface[256];
          surface[0] = '\0';
          for (int k = 0; k < plen; k++) {
            if (k) strncat(surface, " ", sizeof(surface) - strlen(surface) - 1);
            strncat(surface, tokens[i + k], sizeof(surface) - strlen(surface) - 1);
          }
          int first = !seen_has(seen, seen_n, phrase->key);
          if (first) {
            if (seen_n >= seen_cap) {
              seen_cap = seen_cap ? seen_cap * 2 : 32;
              seen = (char **)realloc(seen, sizeof(char *) * (size_t)seen_cap);
            }
            if (seen) seen[seen_n++] = xstrdup(phrase->key);
          }
          push_piece(block, surface, 1, first, phrase->key, phrase->gloss, phrase->zipf);
          i += plen - 1;
          continue;
        }
        char bare[96];
        bare_name(tokens[i], bare, sizeof(bare));
        if (name_has(&names, bare) || name_has(&names, tokens[i])) {
          push_piece(block, tokens[i], 0, 0, NULL, NULL, 0);
          continue;
        }
        if (strcmp(lang, "de") == 0 && i > 0 && starts_upper_name(tokens[i]) && starts_upper_name(tokens[i - 1])) {
          push_piece(block, tokens[i], 0, 0, NULL, NULL, 0);
          continue;
        }
        char lemma[128];
        const LexEntry *entry = lexicon_lookup(lex, tokens[i], lemma, sizeof(lemma));
        if (entry && name_gloss(entry->gloss)) {
          push_piece(block, tokens[i], 0, 0, NULL, NULL, 0);
          continue;
        }
        if (strcmp(lang, "de") == 0) {
          const LexEntry *sep = NULL;
          char sep_lemma[128];
          if (german_separable(lex, tokens, n, i, &sep, sep_lemma, sizeof(sep_lemma)) &&
              lexicon_is_hard(sep, level)) {
            entry = sep;
            snprintf(lemma, sizeof(lemma), "%s", sep_lemma);
          }
        }
        int letter = tokens[i][0] && ((unsigned char)tokens[i][0] >= 0x80 || isalpha((unsigned char)tokens[i][0]));
        if (entry && letter && lexicon_is_hard(entry, level)) {
          int first = !seen_has(seen, seen_n, lemma);
          if (first) {
            if (seen_n >= seen_cap) {
              seen_cap = seen_cap ? seen_cap * 2 : 32;
              seen = (char **)realloc(seen, sizeof(char *) * (size_t)seen_cap);
            }
            if (seen) seen[seen_n++] = xstrdup(lemma);
          }
          push_piece(block, tokens[i], 1, first, lemma, entry->gloss, entry->zipf);
        } else {
          push_piece(block, tokens[i], 0, 0, NULL, NULL, 0);
        }
      }
      free_tokens(tokens, n);
    }
    for (int i = 0; i < seen_n; i++) free(seen[i]);
    free(seen);
  }
  for (int i = 0; i < names.count; i++) free(names.items[i]);
  free(names.items);
  return 1;
}
