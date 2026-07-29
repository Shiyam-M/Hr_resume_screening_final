#include <stdio.h>
#include <stdlib.h>
#include "shortlist_service.h"

static int compare_resume_score_desc(const void *a, const void *b) {
    Resume *ra = *(Resume *const *)a;
    Resume *rb = *(Resume *const *)b;
    if (rb->match_score > ra->match_score) return 1;
    if (rb->match_score < ra->match_score) return -1;
    return 0;
}

void shortlist_service_rank(Resume **resumes, size_t count) {
    if (!resumes || count < 2) {
        return;
    }
    qsort(resumes, count, sizeof(Resume *), compare_resume_score_desc);
}

static void print_row(FILE *out, int rank, const Resume *r) {
    fprintf(out, "%-5d %-22s %-8.4f %s\n",
            rank, r->candidate_name, r->match_score,
            r->shortlisted ? "SHORTLISTED" : "not shortlisted");
}

void shortlist_service_print_report(Resume **resumes, size_t count) {
    if (!resumes) {
        return;
    }
    printf("\n%-5s %-22s %-8s %s\n", "Rank", "Candidate", "Score", "Status");
    printf("--------------------------------------------------------\n");
    for (size_t i = 0; i < count; i++) {
        print_row(stdout, (int)i + 1, resumes[i]);
    }
}

error_t shortlist_service_save_report(Resume **resumes, size_t count, const char *out_path) {
    if (!resumes || !out_path) {
        return ERROR_INVALID_INPUT;
    }

    FILE *out = fopen(out_path, "w");
    if (!out) {
        return ERROR_FILE_NOT_FOUND;
    }

    fprintf(out, "%-5s %-22s %-8s %s\n", "Rank", "Candidate", "Score", "Status");
    fprintf(out, "--------------------------------------------------------\n");
    for (size_t i = 0; i < count; i++) {
        print_row(out, (int)i + 1, resumes[i]);
    }

    fclose(out);
    return SUCCESS;
}
