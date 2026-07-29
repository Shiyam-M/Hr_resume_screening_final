#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "tfidf.h"

HashTable *tfidf_create_doc_frequency_table(void) {
    return hash_table_create(211); /* prime bucket count for corpus-wide table */
}

static void accumulate_visitor(const char *key, int value, void *user_data) {
    (void)value; /* only presence matters for document frequency, not per-doc count */
    HashTable *doc_freq = (HashTable *)user_data;
    (void)hash_table_increment(doc_freq, key);
}

error_t tfidf_accumulate_doc_frequency(HashTable *doc_freq, const HashTable *resume_word_counts) {
    if (!doc_freq || !resume_word_counts) {
        return ERROR_INVALID_INPUT;
    }
    hash_table_for_each(resume_word_counts, accumulate_visitor, doc_freq);
    return SUCCESS;
}

typedef struct {
    TermVector *vec;
    int total_tokens;
    const HashTable *doc_freq;
    size_t num_docs;
} TfidfBuildContext;

static void tfidf_visitor(const char *key, int value, void *user_data) {
    TfidfBuildContext *ctx = (TfidfBuildContext *)user_data;

    double tf = (ctx->total_tokens > 0) ? (double)value / (double)ctx->total_tokens : 0.0;

    int doc_count = 0;
    hash_table_get(ctx->doc_freq, key, &doc_count); /* leaves doc_count=0 if not found */

    double idf = log((double)ctx->num_docs / (double)(1 + doc_count));
    if (idf < 0.0) {
        idf = 0.0; /* clamp: a term in every document contributes no signal */
    }

    term_vector_add(ctx->vec, key, tf * idf);
}

TermVector *tfidf_compute_vector(const HashTable *word_counts, int total_tokens,
                                  const HashTable *doc_freq, size_t num_docs) {
    if (!word_counts || !doc_freq || num_docs == 0) {
        return NULL;
    }

    TermVector *vec = term_vector_create(hash_table_size(word_counts));
    if (!vec) {
        return NULL;
    }

    TfidfBuildContext ctx = { vec, total_tokens, doc_freq, num_docs };
    hash_table_for_each(word_counts, tfidf_visitor, &ctx);
    return vec;
}

void tfidf_print_top_n(TermVector *vec, int n) {
    if (!vec) {
        return;
    }
    term_vector_sort_desc(vec);
    size_t limit = (vec->count < (size_t)n) ? vec->count : (size_t)n;
    for (size_t i = 0; i < limit; i++) {
        printf("    %-20s %.4f\n", vec->terms[i].word, vec->terms[i].weight);
    }
}
