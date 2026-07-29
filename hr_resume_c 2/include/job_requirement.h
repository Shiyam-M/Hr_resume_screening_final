#ifndef JOB_REQUIREMENT_H
#define JOB_REQUIREMENT_H

#include "common.h"
#include "term_vector.h"

/* ---------------------------------------------------------
 * A job requirement is just a weighted keyword vector — the
 * "query" that every resume's TF-IDF vector is compared against
 * with cosine similarity.
 *
 * File format: one keyword per line, e.g.
 *     c
 *     data structures
 *     hash table
 *     git
 * Repeating a keyword on multiple lines increases its weight,
 * letting the recruiter emphasize must-have skills.
 * --------------------------------------------------------- */

typedef struct {
    char title[MAX_WORD_LEN];
    TermVector *keyword_vector;
} JobRequirement;

JobRequirement *job_requirement_load(const char *title, const char *file_path);
void job_requirement_destroy(JobRequirement *job);

#endif /* JOB_REQUIREMENT_H */
