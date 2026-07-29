#ifndef TFIDF_H
#define TFIDF_H

#include "common.h"
#include "hash_table.h"
#include "term_vector.h"

/* ---------------------------------------------------------
 * TF-IDF scoring across a corpus of resumes.
 *
 * Term Frequency (TF)     = count(word, doc) / total_tokens(doc)
 * Inverse Doc Freq (IDF)  = log( num_docs / (1 + doc_count(word)) )
 * TF-IDF                  = TF * IDF
 *
 * Words that appear in almost every resume (e.g. "experience",
 * "team") end up with a low IDF and therefore a low TF-IDF score,
 * while distinctive skill keywords score higher.
 * --------------------------------------------------------- */

/* Create an empty document-frequency table (word -> number of docs
 * containing that word at least once). */
HashTable *tfidf_create_doc_frequency_table(void);

/* Fold one resume's word_counts into the corpus-wide document
 * frequency table. Call this once per resume before computing any
 * TF-IDF vectors. */
error_t tfidf_accumulate_doc_frequency(HashTable *doc_freq, const HashTable *resume_word_counts);

/* Compute a resume's TF-IDF vector given its word counts, its total
 * token count, the corpus-wide document-frequency table, and the
 * total number of documents in the corpus.
 * Caller owns the returned TermVector (term_vector_destroy). */
TermVector *tfidf_compute_vector(const HashTable *word_counts, int total_tokens,
                                  const HashTable *doc_freq, size_t num_docs);

/* Print the top N terms (by TF-IDF weight) from a vector, e.g. for
 * a "top keywords" report. `vec` is sorted in place (descending). */
void tfidf_print_top_n(TermVector *vec, int n);

#endif /* TFIDF_H */
