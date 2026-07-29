#ifndef RESUME_H
#define RESUME_H

#include "common.h"
#include "hash_table.h"
#include "term_vector.h"
#include "trie.h"

/* ---------------------------------------------------------
 * A single candidate's resume: raw word counts (built by the
 * tokenizer), and — once the corpus has been fully processed —
 * a TF-IDF weighted term vector plus its match score against a
 * job requirement.
 * --------------------------------------------------------- */

typedef struct {
    int resume_id;
    char candidate_name[MAX_WORD_LEN];
    char file_path[MAX_PATH_LEN];

    HashTable *word_counts;   /* raw term frequency for this resume   */
    int total_tokens;         /* denominator for TF                    */

    TermVector *tfidf_vector; /* filled in later by tfidf_compute_vector */
    double match_score;       /* filled in later by the matching service */
    int shortlisted;          /* 1 = shortlisted, 0 = not shortlisted    */
} Resume;

/* Allocate a Resume and tokenize `file_path` into its word_counts.
 * Returns NULL on failure (check errno-style via tokenizer return
 * if you need the precise reason). */
Resume *resume_create(int resume_id, const char *candidate_name,
                       const char *file_path, const Trie *stopwords);

void resume_destroy(Resume *resume);

#endif /* RESUME_H */
