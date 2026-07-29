#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "term_vector.h"

TermVector *term_vector_create(size_t initial_capacity) {
    if (initial_capacity == 0) {
        initial_capacity = 16;
    }
    TermVector *vec = malloc(sizeof(TermVector));
    if (!vec) {
        return NULL;
    }
    vec->terms = malloc(initial_capacity * sizeof(WeightedTerm));
    if (!vec->terms) {
        free(vec);
        return NULL;
    }
    vec->count = 0;
    vec->capacity = initial_capacity;
    return vec;
}

error_t term_vector_add(TermVector *vec, const char *word, double weight) {
    if (!vec || !word) {
        return ERROR_INVALID_INPUT;
    }

    if (vec->count == vec->capacity) {
        size_t new_capacity = vec->capacity * 2;
        WeightedTerm *resized = realloc(vec->terms, new_capacity * sizeof(WeightedTerm));
        if (!resized) {
            return ERROR_MEMORY;
        }
        vec->terms = resized;
        vec->capacity = new_capacity;
    }

    strncpy(vec->terms[vec->count].word, word, MAX_WORD_LEN - 1);
    vec->terms[vec->count].word[MAX_WORD_LEN - 1] = '\0';
    vec->terms[vec->count].weight = weight;
    vec->count++;
    return SUCCESS;
}

double term_vector_get(const TermVector *vec, const char *word) {
    if (!vec || !word) {
        return 0.0;
    }
    for (size_t i = 0; i < vec->count; i++) {
        if (strcmp(vec->terms[i].word, word) == 0) {
            return vec->terms[i].weight;
        }
    }
    return 0.0;
}

static int compare_weight_desc(const void *a, const void *b) {
    const WeightedTerm *ta = (const WeightedTerm *)a;
    const WeightedTerm *tb = (const WeightedTerm *)b;
    if (tb->weight > ta->weight) return 1;
    if (tb->weight < ta->weight) return -1;
    return 0;
}

void term_vector_sort_desc(TermVector *vec) {
    if (!vec || vec->count < 2) {
        return;
    }
    qsort(vec->terms, vec->count, sizeof(WeightedTerm), compare_weight_desc);
}

void term_vector_destroy(TermVector *vec) {
    if (!vec) {
        return;
    }
    free(vec->terms);
    free(vec);
}
