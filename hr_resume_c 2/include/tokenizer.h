#ifndef TOKENIZER_H
#define TOKENIZER_H

#include "common.h"
#include "hash_table.h"
#include "trie.h"

/* ---------------------------------------------------------
 * Tokenizer: turns raw resume/job-description text into a
 * word-frequency HashTable, skipping stopwords held in a Trie.
 * --------------------------------------------------------- */

/* Populate a default English stopword trie (the, and, a, of, to, ...).
 * Caller owns the returned Trie and must call trie_destroy(). */
Trie *tokenizer_build_stopword_trie(void);

/* Tokenize `text`, lowercase + strip punctuation, skip stopwords and
 * words shorter than 2 characters, and increment counts in `out_counts`.
 * `out_total_tokens` (optional) receives the number of tokens counted
 * (post-stopword-filtering) — used later as the TF denominator.
 * Returns SUCCESS or ERROR_INVALID_INPUT. */
error_t tokenizer_process_text(const char *text, const Trie *stopwords,
                                HashTable *out_counts, int *out_total_tokens);

/* Convenience wrapper: reads an entire file into memory, then calls
 * tokenizer_process_text(). Returns ERROR_FILE_NOT_FOUND if the file
 * can't be opened. */
error_t tokenizer_process_file(const char *file_path, const Trie *stopwords,
                                HashTable *out_counts, int *out_total_tokens);

#endif /* TOKENIZER_H */
