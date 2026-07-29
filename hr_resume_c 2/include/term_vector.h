#ifndef TERM_VECTOR_H
#define TERM_VECTOR_H

#include <stddef.h>
#include "common.h"
#include "hash_table.h"

/* ---------------------------------------------------------
 * A sparse "word -> weight" vector.
 * Used to represent:
 *   - a resume's TF-IDF vector
 *   - a job requirement's keyword vector
 * so both can be compared with cosine similarity.
 * --------------------------------------------------------- */

typedef struct {
    char word[MAX_WORD_LEN];
    double weight;
} WeightedTerm;

typedef struct {
    WeightedTerm *terms;
    size_t count;
    size_t capacity;
} TermVector;

TermVector *term_vector_create(size_t initial_capacity);
error_t term_vector_add(TermVector *vec, const char *word, double weight);
double term_vector_get(const TermVector *vec, const char *word);

/* Sort terms by weight descending (used to print/report top keywords). */
void term_vector_sort_desc(TermVector *vec);

void term_vector_destroy(TermVector *vec);

#endif /* TERM_VECTOR_H */
