#ifndef COSINE_SIMILARITY_H
#define COSINE_SIMILARITY_H

#include "term_vector.h"

/* ---------------------------------------------------------
 * Cosine similarity between two sparse weighted term vectors:
 *
 *   cos(A, B) = (A . B) / (||A|| * ||B||)
 *
 * Result is in [0, 1] for non-negative weights (TF-IDF and
 * keyword-count weights are always >= 0). 1.0 = identical
 * direction (perfect keyword overlap), 0.0 = no shared terms.
 * --------------------------------------------------------- */
double cosine_similarity(const TermVector *a, const TermVector *b);

#endif /* COSINE_SIMILARITY_H */
