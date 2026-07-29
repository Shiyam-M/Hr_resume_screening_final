#include <stdio.h>
#include <stdlib.h>
#include "common.h"
#include "hash_table.h"
#include "trie.h"
#include "tokenizer.h"
#include "term_vector.h"
#include "tfidf.h"
#include "cosine_similarity.h"
#include "resume.h"
#include "job_requirement.h"
#include "matching_service.h"
#include "shortlist_service.h"

/* Hardcoded resume list for this milestone. In a later phase this
 * would come from scanning a directory (Resume Intake Module) or a
 * config file instead of being hardcoded here. */
typedef struct {
    const char *candidate_name;
    const char *file_path;
} ResumeEntry;

static const ResumeEntry RESUME_ENTRIES[] = {
    { "Arjun Mehta",           "data/resumes/candidate_1_arjun.txt"   },
    { "Priya Nair",            "data/resumes/candidate_2_priya.txt"   },
    { "Karthik Subramaniam",   "data/resumes/candidate_3_karthik.txt" },
    { "Divya Krishnan",        "data/resumes/candidate_4_divya.pdf"   },
};
static const size_t RESUME_COUNT = sizeof(RESUME_ENTRIES) / sizeof(RESUME_ENTRIES[0]);

static void print_section(const char *title) {
    printf("\n========================================================\n");
    printf(" %s\n", title);
    printf("========================================================\n");
}

/* Runs the job-requirement, matching, and shortlist stages (steps 5-7 of
 * the pipeline). Kept as its own function — rather than inlined in main()
 * with a goto for the early-exit case — so every early-return path has a
 * single, obvious, local cleanup instead of jumping across scopes
 * (MISRA C:2012 Rule 15.1: avoid goto). */
static error_t run_job_matching_stage(Resume **resumes, size_t loaded_count,
                                       const char *job_requirements_path) {
    print_section("Job Requirements");
    JobRequirement *job = job_requirement_load("C Developer Intern", job_requirements_path);
    if (!job) {
        fprintf(stderr, "Fatal: could not load job requirements.\n");
        return ERROR_FILE_NOT_FOUND;
    }
    printf("Loaded job requirement '%s' with %lu distinct keywords.\n",
           job->title, (unsigned long)job->keyword_vector->count);

    Trie *required_skills_trie = trie_create();
    if (!required_skills_trie) {
        fprintf(stderr, "Warning: could not build required-skills trie - "
                        "skill tagging will be skipped.\n");
    } else {
        for (size_t i = 0; i < job->keyword_vector->count; i++) {
            /* A single failed insert here only means one keyword won't be
             * tagged "[required skill]" in the report later - cosmetic,
             * not fatal - so it is deliberately discarded rather than
             * aborting the whole pipeline. */
            (void)trie_insert(required_skills_trie, job->keyword_vector->terms[i].word);
        }
    }

    printf("\nRequired keywords: ");
    for (size_t i = 0; i < job->keyword_vector->count; i++) {
        printf("%s%s", job->keyword_vector->terms[i].word,
               (i + 1 < job->keyword_vector->count) ? ", " : "\n");
    }

    /* Quick demonstration of the skills trie doing fast dictionary lookups
     * against each resume's top TF-IDF keyword. */
    print_section("Skill Recognition (Trie Lookup)");
    for (size_t i = 0; i < loaded_count; i++) {
        term_vector_sort_desc(resumes[i]->tfidf_vector);
        printf("\n%s - top keywords matched against required skills:\n",
               resumes[i]->candidate_name);
        size_t limit = resumes[i]->tfidf_vector->count < 8U ? resumes[i]->tfidf_vector->count : 8U;
        for (size_t k = 0; k < limit; k++) {
            const char *word = resumes[i]->tfidf_vector->terms[k].word;
            int is_required_skill = trie_search(required_skills_trie, word);
            printf("    %-20s %s\n", word, is_required_skill ? "[required skill]" : "");
        }
    }

    /* ---- Job Matching (cosine similarity + threshold) ---- */
    print_section("Job Matching - Cosine Similarity");
    matching_service_score_all(resumes, loaded_count, job, DEFAULT_MATCH_THRESHOLD);
    for (size_t i = 0; i < loaded_count; i++) {
        printf("%-22s match score = %.4f  (threshold = %.2f)\n",
               resumes[i]->candidate_name, resumes[i]->match_score, DEFAULT_MATCH_THRESHOLD);
    }

    /* ---- Shortlist Generation ---- */
    print_section("Shortlist Report");
    shortlist_service_rank(resumes, loaded_count);
    shortlist_service_print_report(resumes, loaded_count);

    error_t save_result = shortlist_service_save_report(resumes, loaded_count,
                                                          "shortlist_report.txt");
    if (save_result == SUCCESS) {
        printf("\nShortlist report saved to shortlist_report.txt\n");
    } else {
        fprintf(stderr, "\nWarning: could not save shortlist report (error %d)\n", save_result);
    }

    trie_destroy(required_skills_trie);
    job_requirement_destroy(job);
    return SUCCESS;
}

int main(void) {
    print_section("HR Resume Screening System - Word Frequency + TF-IDF Pipeline");

    /* ---- 1. Stopword Trie (tokenizer support) ---- */
    Trie *stopwords = tokenizer_build_stopword_trie();
    if (!stopwords) {
        fprintf(stderr, "Fatal: could not build stopword trie\n");
        return EXIT_FAILURE;
    }
    printf("Loaded stopword trie with %lu words.\n", (unsigned long)trie_size(stopwords));

    /* ---- 2. Resume Intake + Word Frequency Analysis (Hash Table) ---- */
    print_section("Resume Intake & Word Frequency Analysis");
    Resume *resumes[RESUME_COUNT];
    size_t loaded_count = 0;

    for (size_t i = 0; i < RESUME_COUNT; i++) {
        Resume *r = resume_create((int)i + 1, RESUME_ENTRIES[i].candidate_name,
                                   RESUME_ENTRIES[i].file_path, stopwords);
        if (!r) {
            fprintf(stderr, "Skipping candidate '%s' - failed to load resume.\n",
                    RESUME_ENTRIES[i].candidate_name);
            continue;
        }
        resumes[loaded_count++] = r;
        printf("Loaded '%s' - %lu unique words, %d total tokens\n",
               r->candidate_name, (unsigned long)hash_table_size(r->word_counts), r->total_tokens);
    }

    if (loaded_count == 0) {
        fprintf(stderr, "Fatal: no resumes could be loaded.\n");
        trie_destroy(stopwords);
        return EXIT_FAILURE;
    }

    /* ---- 3. Document Frequency across the corpus (for TF-IDF) ---- */
    HashTable *doc_freq = tfidf_create_doc_frequency_table();
    for (size_t i = 0; i < loaded_count; i++) {
        (void)tfidf_accumulate_doc_frequency(doc_freq, resumes[i]->word_counts);
    }

    /* ---- 4. Compute TF-IDF vector per resume ---- */
    print_section("TF-IDF Analysis - Top Keywords per Resume");
    for (size_t i = 0; i < loaded_count; i++) {
        resumes[i]->tfidf_vector = tfidf_compute_vector(
            resumes[i]->word_counts, resumes[i]->total_tokens, doc_freq, loaded_count);

        printf("\n%s:\n", resumes[i]->candidate_name);
        tfidf_print_top_n(resumes[i]->tfidf_vector, TOP_N_KEYWORDS);
    }

    /* ---- 5-7. Job Requirements, Matching, Shortlist ---- */
    error_t stage_result = run_job_matching_stage(resumes, loaded_count,
                                                   "data/job_requirements.txt");
    if (stage_result != SUCCESS) {
        fprintf(stderr, "Job matching stage exited early (error %d); "
                        "resumes were still loaded and analyzed above.\n", stage_result);
    }

    /* ---- 8. Cleanup (always runs, single exit path) ---- */
    for (size_t i = 0; i < loaded_count; i++) {
        resume_destroy(resumes[i]);
    }
    hash_table_destroy(doc_freq);
    trie_destroy(stopwords);

    return (stage_result == SUCCESS) ? EXIT_SUCCESS : EXIT_FAILURE;
}
