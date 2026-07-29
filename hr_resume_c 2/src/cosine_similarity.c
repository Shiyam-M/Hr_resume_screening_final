#include <math.h>
#include "cosine_similarity.h"

double cosine_similarity(const TermVector *a, const TermVector *b) {
    if (!a || !b || a->count == 0 || b->count == 0) {
        return 0.0;
    }

    /* Dot product: walk the smaller vector, look up matching terms
     * in the other. Only shared words contribute (product with any
     * word missing from the other vector is implicitly 0). */
    const TermVector *smaller = (a->count <= b->count) ? a : b;
    const TermVector *larger  = (a->count <= b->count) ? b : a;

    double dot = 0.0;
    for (size_t i = 0; i < smaller->count; i++) {
        double other_weight = term_vector_get(larger, smaller->terms[i].word);
        if (other_weight != 0.0) {
            dot += smaller->terms[i].weight * other_weight;
        }
    }

    double norm_a = 0.0;
    for (size_t i = 0; i < a->count; i++) {
        norm_a += a->terms[i].weight * a->terms[i].weight;
    }
    norm_a = sqrt(norm_a);

    double norm_b = 0.0;
    for (size_t i = 0; i < b->count; i++) {
        norm_b += b->terms[i].weight * b->terms[i].weight;
    }
    norm_b = sqrt(norm_b);

    if (norm_a == 0.0 || norm_b == 0.0) {
        return 0.0;
    }

    return dot / (norm_a * norm_b);
}
