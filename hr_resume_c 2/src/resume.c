#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "resume.h"
#include "tokenizer.h"
#include "pdf_converter.h"

Resume *resume_create(int resume_id, const char *candidate_name,
                       const char *file_path, const Trie *stopwords) {
    if (!candidate_name || !file_path) {
        return NULL;
    }

    Resume *resume = malloc(sizeof(Resume));
    if (!resume) {
        return NULL;
    }

    resume->resume_id = resume_id;
    strncpy(resume->candidate_name, candidate_name, MAX_WORD_LEN - 1);
    resume->candidate_name[MAX_WORD_LEN - 1] = '\0';
    strncpy(resume->file_path, file_path, MAX_PATH_LEN - 1);
    resume->file_path[MAX_PATH_LEN - 1] = '\0';

    resume->word_counts = hash_table_create(101);
    if (!resume->word_counts) {
        free(resume);
        return NULL;
    }

    resume->total_tokens = 0;
    resume->tfidf_vector = NULL;
    resume->match_score = 0.0;
    resume->shortlisted = 0;

    /* If the resume is a PDF, convert it to a sibling .txt file first
     * (same directory, extension swapped) and tokenize that instead of
     * the original. Plain-text resumes skip this step entirely. */
    const char *tokenize_path = file_path;
    char converted_path[MAX_PATH_LEN];

    if (pdf_converter_is_pdf(file_path)) {
        size_t len = strlen(file_path);
        if (len >= MAX_PATH_LEN) {
            fprintf(stderr, "[ResumeService] Path too long to convert: %s\n", file_path);
            hash_table_destroy(resume->word_counts);
            free(resume);
            return NULL;
        }
        strncpy(converted_path, file_path, MAX_PATH_LEN - 1);
        converted_path[MAX_PATH_LEN - 1] = '\0';
        /* len >= 4 is guaranteed by pdf_converter_is_pdf() returning true */
        strcpy(converted_path + (len - 4), ".txt");

        error_t conv_result = pdf_converter_to_text(file_path, converted_path);
        if (conv_result != SUCCESS) {
            fprintf(stderr, "[ResumeService] Failed to convert PDF '%s' (candidate: %s): error %d\n",
                    file_path, candidate_name, conv_result);
            hash_table_destroy(resume->word_counts);
            free(resume);
            return NULL;
        }
        tokenize_path = converted_path;
    }

    error_t result = tokenizer_process_file(tokenize_path, stopwords,
                                             resume->word_counts, &resume->total_tokens);
    if (result != SUCCESS) {
        fprintf(stderr, "[ResumeService] Failed to load '%s' (candidate: %s): error %d\n",
                tokenize_path, candidate_name, result);
        hash_table_destroy(resume->word_counts);
        free(resume);
        return NULL;
    }

    return resume;
}

void resume_destroy(Resume *resume) {
    if (!resume) {
        return;
    }
    hash_table_destroy(resume->word_counts);
    term_vector_destroy(resume->tfidf_vector);
    free(resume);
}
