#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "job_requirement.h"
#include "hash_table.h"

/* Job-requirement keywords are recruiter-specified and deliberate
 * (e.g. "c", "git"), so — unlike the resume tokenizer — we do NOT
 * apply a minimum word length or a stopword filter here. Every
 * word the recruiter typed is treated as significant. */
static void count_words(const char *line, HashTable *counts) {
    char word[MAX_WORD_LEN];
    size_t wlen = 0;

    for (const char *p = line; ; p++) {
        char c = *p;
        int is_letter = isalpha((unsigned char)c);

        if (is_letter && wlen < MAX_WORD_LEN - 1) {
            word[wlen++] = (char)tolower((unsigned char)c);
            continue;
        }

        if (wlen > 0) {
            word[wlen] = '\0';
            (void)hash_table_increment(counts, word);
            wlen = 0;
        }

        if (c == '\0') {
            break;
        }
    }
}

typedef struct {
    TermVector *vec;
} BuildContext;

static void to_vector_visitor(const char *key, int value, void *user_data) {
    BuildContext *ctx = (BuildContext *)user_data;
    term_vector_add(ctx->vec, key, (double)value);
}

JobRequirement *job_requirement_load(const char *title, const char *file_path) {
    if (!title || !file_path) {
        return NULL;
    }

    FILE *fp = fopen(file_path, "r");
    if (!fp) {
        fprintf(stderr, "[JobRequirement] Could not open '%s'\n", file_path);
        return NULL;
    }

    HashTable *counts = hash_table_create(53);
    if (!counts) {
        fclose(fp);
        return NULL;
    }

    char line[MAX_LINE_LEN];
    while (fgets(line, sizeof(line), fp)) {
        count_words(line, counts);
    }
    fclose(fp);

    JobRequirement *job = malloc(sizeof(JobRequirement));
    if (!job) {
        hash_table_destroy(counts);
        return NULL;
    }
    strncpy(job->title, title, MAX_WORD_LEN - 1);
    job->title[MAX_WORD_LEN - 1] = '\0';

    job->keyword_vector = term_vector_create(hash_table_size(counts));
    if (!job->keyword_vector) {
        hash_table_destroy(counts);
        free(job);
        return NULL;
    }

    BuildContext ctx = { job->keyword_vector };
    hash_table_for_each(counts, to_vector_visitor, &ctx);
    hash_table_destroy(counts);

    return job;
}

void job_requirement_destroy(JobRequirement *job) {
    if (!job) {
        return;
    }
    term_vector_destroy(job->keyword_vector);
    free(job);
}
