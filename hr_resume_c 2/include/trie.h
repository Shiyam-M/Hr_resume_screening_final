#ifndef TRIE_H
#define TRIE_H

#include "common.h"

/* ---------------------------------------------------------
 * Trie (prefix tree) over lowercase letters a-z.
 *
 * Two uses in this project:
 *   1. Stopword dictionary — O(word length) lookup to decide
 *      whether a token should be discarded before counting
 *      word frequency (much faster than scanning a stopword
 *      array for every token).
 *   2. Skill/keyword dictionary — lets the job-matching module
 *      check whether a resume token is a *known* skill keyword,
 *      and supports prefix queries (e.g. "prog" -> "programming").
 * --------------------------------------------------------- */

#define TRIE_ALPHABET_SIZE 26

typedef struct TrieNode {
    struct TrieNode *children[TRIE_ALPHABET_SIZE];
    int is_end_of_word;
} TrieNode;

typedef struct {
    TrieNode *root;
    size_t word_count;
} Trie;

/* Create an empty trie. Returns NULL on allocation failure. */
Trie *trie_create(void);

/* Insert a lowercase word into the trie.
 * Non-letter characters are rejected (ERROR_INVALID_INPUT). */
error_t trie_insert(Trie *trie, const char *word);

/* Returns 1 if `word` was inserted exactly, 0 otherwise. */
int trie_search(const Trie *trie, const char *word);

/* Returns 1 if any inserted word starts with `prefix`, 0 otherwise. */
int trie_starts_with(const Trie *trie, const char *prefix);

size_t trie_size(const Trie *trie);

/* Free every node in the trie. */
void trie_destroy(Trie *trie);

#endif /* TRIE_H */
