/* ---------------------------------------------------------
 * test.c — CUnit test suite for the HR Resume Screening System.
 *
 * Covers: hash_table, trie, tokenizer, term_vector, tfidf,
 * cosine_similarity, job_requirement, matching_service,
 * pdf_converter (path/extension logic only — no real PDF is
 * converted during unit tests, that's covered by running the
 * full program against data/resumes/candidate_4_divya.pdf).
 *
 * Build & run: see "CUnit setup steps" in the accompanying
 * explanation, or just `make test`.
 * --------------------------------------------------------- */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <CUnit/Basic.h>

#include "common.h"
#include "hash_table.h"
#include "trie.h"
#include "tokenizer.h"
#include "term_vector.h"
#include "tfidf.h"
#include "cosine_similarity.h"
#include "job_requirement.h"
#include "resume.h"
#include "matching_service.h"
#include "pdf_converter.h"

#define ASSERT_DOUBLE_EQ(a, b) CU_ASSERT(fabs((a) - (b)) < 1e-9)

/* =========================================================
 * Hash Table tests
 * ========================================================= */

static void test_hash_table_create_destroy(void) {
    HashTable *t = hash_table_create(11);
    CU_ASSERT_PTR_NOT_NULL(t);
    CU_ASSERT_EQUAL(hash_table_size(t), 0U);
    hash_table_destroy(t);
    hash_table_destroy(NULL); /* must not crash */
}

static void test_hash_table_increment_new_key(void) {
    HashTable *t = hash_table_create(11);
    error_t result = hash_table_increment(t, "hello");
    CU_ASSERT_EQUAL(result, SUCCESS);
    CU_ASSERT_EQUAL(hash_table_size(t), 1U);

    int value = 0;
    CU_ASSERT_EQUAL(hash_table_get(t, "hello", &value), SUCCESS);
    CU_ASSERT_EQUAL(value, 1);

    hash_table_destroy(t);
}

static void test_hash_table_increment_existing_key(void) {
    HashTable *t = hash_table_create(11);
    hash_table_increment(t, "c");
    hash_table_increment(t, "c");
    hash_table_increment(t, "c");

    int value = 0;
    CU_ASSERT_EQUAL(hash_table_get(t, "c", &value), SUCCESS);
    CU_ASSERT_EQUAL(value, 3);
    CU_ASSERT_EQUAL(hash_table_size(t), 1U); /* still one distinct key */

    hash_table_destroy(t);
}

static void test_hash_table_get_missing_key(void) {
    HashTable *t = hash_table_create(11);
    int value = 0;
    CU_ASSERT_EQUAL(hash_table_get(t, "nope", &value), ERROR_NOT_FOUND);
    hash_table_destroy(t);
}

static void test_hash_table_contains(void) {
    HashTable *t = hash_table_create(11);
    hash_table_increment(t, "pointer");
    CU_ASSERT_TRUE(hash_table_contains(t, "pointer"));
    CU_ASSERT_FALSE(hash_table_contains(t, "reference"));
    hash_table_destroy(t);
}

static void test_hash_table_invalid_input(void) {
    HashTable *t = hash_table_create(11);
    CU_ASSERT_EQUAL(hash_table_increment(NULL, "x"), ERROR_INVALID_INPUT);
    CU_ASSERT_EQUAL(hash_table_increment(t, NULL), ERROR_INVALID_INPUT);
    hash_table_destroy(t);
}

/* =========================================================
 * Trie tests
 * ========================================================= */

static void test_trie_insert_and_search(void) {
    Trie *trie = trie_create();
    CU_ASSERT_EQUAL(trie_insert(trie, "git"), SUCCESS);
    CU_ASSERT_EQUAL(trie_insert(trie, "gdb"), SUCCESS);

    CU_ASSERT_TRUE(trie_search(trie, "git"));
    CU_ASSERT_TRUE(trie_search(trie, "gdb"));
    CU_ASSERT_FALSE(trie_search(trie, "grep")); /* not inserted */
    CU_ASSERT_FALSE(trie_search(trie, "gi"));   /* prefix only, not a full word */

    trie_destroy(trie);
}

static void test_trie_starts_with(void) {
    Trie *trie = trie_create();
    trie_insert(trie, "programming");

    CU_ASSERT_TRUE(trie_starts_with(trie, "prog"));
    CU_ASSERT_TRUE(trie_starts_with(trie, "programming"));
    CU_ASSERT_FALSE(trie_starts_with(trie, "python"));

    trie_destroy(trie);
}

static void test_trie_duplicate_insert_does_not_double_count(void) {
    Trie *trie = trie_create();
    trie_insert(trie, "linux");
    trie_insert(trie, "linux");
    CU_ASSERT_EQUAL(trie_size(trie), 1U);
    trie_destroy(trie);
}

static void test_trie_rejects_non_letters(void) {
    Trie *trie = trie_create();
    CU_ASSERT_EQUAL(trie_insert(trie, "c99"), ERROR_INVALID_INPUT);
    CU_ASSERT_EQUAL(trie_insert(trie, ""), ERROR_INVALID_INPUT);
    trie_destroy(trie);
}

/* =========================================================
 * Tokenizer tests
 * ========================================================= */

static void test_tokenizer_basic_counts(void) {
    HashTable *counts = hash_table_create(11);
    int total = 0;
    error_t result = tokenizer_process_text("C code uses pointers. Pointers are powerful.",
                                             NULL, counts, &total);
    CU_ASSERT_EQUAL(result, SUCCESS);

    int value = 0;
    CU_ASSERT_EQUAL(hash_table_get(counts, "pointers", &value), SUCCESS);
    CU_ASSERT_EQUAL(value, 2); /* "Pointers" lowercased should match "pointers" */

    hash_table_destroy(counts);
}

static void test_tokenizer_filters_stopwords(void) {
    Trie *stopwords = tokenizer_build_stopword_trie();
    HashTable *counts = hash_table_create(11);
    int total = 0;

    tokenizer_process_text("the quick and the dedicated developer", stopwords, counts, &total);

    CU_ASSERT_FALSE(hash_table_contains(counts, "the"));
    CU_ASSERT_FALSE(hash_table_contains(counts, "and"));
    CU_ASSERT_TRUE(hash_table_contains(counts, "quick"));
    CU_ASSERT_TRUE(hash_table_contains(counts, "developer"));

    hash_table_destroy(counts);
    trie_destroy(stopwords);
}

static void test_tokenizer_filters_short_words(void) {
    HashTable *counts = hash_table_create(11);
    int total = 0;
    /* single-letter tokens like "a", "I" should be dropped (min length 2) */
    tokenizer_process_text("a I am ok", NULL, counts, &total);

    CU_ASSERT_FALSE(hash_table_contains(counts, "a"));
    CU_ASSERT_FALSE(hash_table_contains(counts, "i"));
    CU_ASSERT_TRUE(hash_table_contains(counts, "am"));
    CU_ASSERT_TRUE(hash_table_contains(counts, "ok"));

    hash_table_destroy(counts);
}

static void test_tokenizer_missing_file(void) {
    HashTable *counts = hash_table_create(11);
    int total = 0;
    error_t result = tokenizer_process_file("does/not/exist.txt", NULL, counts, &total);
    CU_ASSERT_EQUAL(result, ERROR_FILE_NOT_FOUND);
    hash_table_destroy(counts);
}

/* =========================================================
 * Term Vector tests
 * ========================================================= */

static void test_term_vector_add_and_get(void) {
    TermVector *vec = term_vector_create(4);
    term_vector_add(vec, "hash", 0.75);
    term_vector_add(vec, "table", 0.50);

    ASSERT_DOUBLE_EQ(term_vector_get(vec, "hash"), 0.75);
    ASSERT_DOUBLE_EQ(term_vector_get(vec, "table"), 0.50);
    ASSERT_DOUBLE_EQ(term_vector_get(vec, "missing"), 0.0);

    term_vector_destroy(vec);
}

static void test_term_vector_grows_past_initial_capacity(void) {
    TermVector *vec = term_vector_create(2); /* deliberately tiny */
    for (int i = 0; i < 10; i++) {
        char word[16];
        snprintf(word, sizeof(word), "word%d", i);
        term_vector_add(vec, word, (double)i);
    }
    CU_ASSERT_EQUAL(vec->count, 10U);
    ASSERT_DOUBLE_EQ(term_vector_get(vec, "word7"), 7.0);
    term_vector_destroy(vec);
}

static void test_term_vector_sort_desc(void) {
    TermVector *vec = term_vector_create(4);
    term_vector_add(vec, "low", 0.1);
    term_vector_add(vec, "high", 0.9);
    term_vector_add(vec, "mid", 0.5);

    term_vector_sort_desc(vec);

    CU_ASSERT_STRING_EQUAL(vec->terms[0].word, "high");
    CU_ASSERT_STRING_EQUAL(vec->terms[1].word, "mid");
    CU_ASSERT_STRING_EQUAL(vec->terms[2].word, "low");

    term_vector_destroy(vec);
}

/* =========================================================
 * TF-IDF tests
 * ========================================================= */

static void test_tfidf_common_word_scores_lower_than_rare_word(void) {
    /* Two resumes both mention "team"; only one mentions "kubernetes". */
    HashTable *doc1 = hash_table_create(11);
    hash_table_increment(doc1, "team");
    hash_table_increment(doc1, "kubernetes");

    HashTable *doc2 = hash_table_create(11);
    hash_table_increment(doc2, "team");
    hash_table_increment(doc2, "budget");

    HashTable *doc_freq = tfidf_create_doc_frequency_table();
    tfidf_accumulate_doc_frequency(doc_freq, doc1);
    tfidf_accumulate_doc_frequency(doc_freq, doc2);

    TermVector *vec1 = tfidf_compute_vector(doc1, 2, doc_freq, 2);

    double team_score = term_vector_get(vec1, "team");
    double kube_score = term_vector_get(vec1, "kubernetes");

    /* "team" appears in both docs (idf lower); "kubernetes" only in doc1
     * (idf higher) -> kubernetes should score higher despite equal raw
     * frequency (1 each). */
    CU_ASSERT_TRUE(kube_score > team_score);

    term_vector_destroy(vec1);
    hash_table_destroy(doc1);
    hash_table_destroy(doc2);
    hash_table_destroy(doc_freq);
}

static void test_tfidf_word_in_every_doc_scores_zero(void) {
    HashTable *doc1 = hash_table_create(11);
    hash_table_increment(doc1, "experience");

    HashTable *doc2 = hash_table_create(11);
    hash_table_increment(doc2, "experience");

    HashTable *doc_freq = tfidf_create_doc_frequency_table();
    tfidf_accumulate_doc_frequency(doc_freq, doc1);
    tfidf_accumulate_doc_frequency(doc_freq, doc2);

    TermVector *vec1 = tfidf_compute_vector(doc1, 1, doc_freq, 2);
    /* log(2 / (1+2)) is negative -> clamped to 0.0 by tfidf_compute_vector */
    ASSERT_DOUBLE_EQ(term_vector_get(vec1, "experience"), 0.0);

    term_vector_destroy(vec1);
    hash_table_destroy(doc1);
    hash_table_destroy(doc2);
    hash_table_destroy(doc_freq);
}

/* =========================================================
 * Cosine Similarity tests
 * ========================================================= */

static void test_cosine_similarity_identical_vectors(void) {
    TermVector *a = term_vector_create(2);
    term_vector_add(a, "c", 1.0);
    term_vector_add(a, "git", 1.0);

    TermVector *b = term_vector_create(2);
    term_vector_add(b, "c", 1.0);
    term_vector_add(b, "git", 1.0);

    ASSERT_DOUBLE_EQ(cosine_similarity(a, b), 1.0);

    term_vector_destroy(a);
    term_vector_destroy(b);
}

static void test_cosine_similarity_no_overlap(void) {
    TermVector *a = term_vector_create(1);
    term_vector_add(a, "c", 1.0);

    TermVector *b = term_vector_create(1);
    term_vector_add(b, "marketing", 1.0);

    ASSERT_DOUBLE_EQ(cosine_similarity(a, b), 0.0);

    term_vector_destroy(a);
    term_vector_destroy(b);
}

static void test_cosine_similarity_partial_overlap_between_zero_and_one(void) {
    TermVector *a = term_vector_create(3);
    term_vector_add(a, "c", 1.0);
    term_vector_add(a, "git", 1.0);
    term_vector_add(a, "linux", 1.0);

    TermVector *b = term_vector_create(2);
    term_vector_add(b, "c", 1.0);
    term_vector_add(b, "excel", 1.0);

    double score = cosine_similarity(a, b);
    CU_ASSERT_TRUE(score > 0.0);
    CU_ASSERT_TRUE(score < 1.0);

    term_vector_destroy(a);
    term_vector_destroy(b);
}

static void test_cosine_similarity_empty_vector(void) {
    TermVector *a = term_vector_create(1);
    TermVector *b = term_vector_create(1);
    term_vector_add(b, "c", 1.0);

    ASSERT_DOUBLE_EQ(cosine_similarity(a, b), 0.0);
    ASSERT_DOUBLE_EQ(cosine_similarity(NULL, b), 0.0);

    term_vector_destroy(a);
    term_vector_destroy(b);
}

/* =========================================================
 * PDF converter tests (extension / path logic only — no real
 * conversion here, that needs pdftotext installed + a real file,
 * which is exercised by running the full program instead).
 * ========================================================= */

static void test_pdf_converter_is_pdf(void) {
    CU_ASSERT_TRUE(pdf_converter_is_pdf("resume.pdf"));
    CU_ASSERT_TRUE(pdf_converter_is_pdf("resume.PDF"));
    CU_ASSERT_FALSE(pdf_converter_is_pdf("resume.txt"));
    CU_ASSERT_FALSE(pdf_converter_is_pdf("resume"));
    CU_ASSERT_FALSE(pdf_converter_is_pdf(NULL));
}

static void test_pdf_converter_rejects_missing_file(void) {
    error_t result = pdf_converter_to_text("does/not/exist.pdf", "/tmp/out.txt");
    CU_ASSERT_EQUAL(result, ERROR_FILE_NOT_FOUND);
}

static void test_pdf_converter_rejects_invalid_input(void) {
    CU_ASSERT_EQUAL(pdf_converter_to_text(NULL, "/tmp/out.txt"), ERROR_INVALID_INPUT);
    CU_ASSERT_EQUAL(pdf_converter_to_text("a.pdf", NULL), ERROR_INVALID_INPUT);
    CU_ASSERT_EQUAL(pdf_converter_to_text("", "/tmp/out.txt"), ERROR_INVALID_INPUT);
}

/* =========================================================
 * Matching Service tests
 * ========================================================= */

static void test_matching_service_threshold_classification(void) {
    /* Build a minimal Resume-like scenario without touching the file
     * system: construct a JobRequirement's vector directly and a fake
     * TermVector standing in for a resume's TF-IDF vector. */
    JobRequirement job;
    strncpy(job.title, "Test Job", MAX_WORD_LEN - 1);
    job.title[MAX_WORD_LEN - 1] = '\0';
    job.keyword_vector = term_vector_create(2);
    term_vector_add(job.keyword_vector, "c", 1.0);
    term_vector_add(job.keyword_vector, "git", 1.0);

    Resume resume;
    memset(&resume, 0, sizeof(resume));
    strncpy(resume.candidate_name, "Test Candidate", MAX_WORD_LEN - 1);
    resume.tfidf_vector = term_vector_create(2);
    term_vector_add(resume.tfidf_vector, "c", 0.8);
    term_vector_add(resume.tfidf_vector, "git", 0.6);

    error_t result = matching_service_score_resume(&resume, &job, 0.05);
    CU_ASSERT_EQUAL(result, SUCCESS);
    CU_ASSERT_TRUE(resume.match_score > 0.0);
    CU_ASSERT_EQUAL(resume.shortlisted, 1);

    /* Now with an unrealistically high threshold, the same resume
     * should NOT be shortlisted. */
    matching_service_score_resume(&resume, &job, 0.999);
    CU_ASSERT_EQUAL(resume.shortlisted, 0);

    term_vector_destroy(job.keyword_vector);
    term_vector_destroy(resume.tfidf_vector);
}

static void test_matching_service_invalid_input(void) {
    error_t result = matching_service_score_resume(NULL, NULL, 0.05);
    CU_ASSERT_EQUAL(result, ERROR_INVALID_INPUT);
}

/* =========================================================
 * Suite wiring
 * ========================================================= */

typedef struct {
    const char *name;
    CU_TestFunc func;
} TestCase;

static int add_tests(CU_pSuite suite, const TestCase *cases, size_t count) {
    for (size_t i = 0; i < count; i++) {
        if (CU_add_test(suite, cases[i].name, cases[i].func) == NULL) {
            return 0;
        }
    }
    return 1;
}

int main(void) {
    if (CU_initialize_registry() != CUE_SUCCESS) {
        return CU_get_error();
    }

    CU_pSuite hash_suite = CU_add_suite("HashTable", NULL, NULL);
    CU_pSuite trie_suite = CU_add_suite("Trie", NULL, NULL);
    CU_pSuite tokenizer_suite = CU_add_suite("Tokenizer", NULL, NULL);
    CU_pSuite term_vector_suite = CU_add_suite("TermVector", NULL, NULL);
    CU_pSuite tfidf_suite = CU_add_suite("TFIDF", NULL, NULL);
    CU_pSuite cosine_suite = CU_add_suite("CosineSimilarity", NULL, NULL);
    CU_pSuite pdf_suite = CU_add_suite("PdfConverter", NULL, NULL);
    CU_pSuite matching_suite = CU_add_suite("MatchingService", NULL, NULL);

    if (!hash_suite || !trie_suite || !tokenizer_suite || !term_vector_suite ||
        !tfidf_suite || !cosine_suite || !pdf_suite || !matching_suite) {
        CU_cleanup_registry();
        return CU_get_error();
    }

    const TestCase hash_tests[] = {
        { "create_destroy",             test_hash_table_create_destroy },
        { "increment_new_key",          test_hash_table_increment_new_key },
        { "increment_existing_key",     test_hash_table_increment_existing_key },
        { "get_missing_key",            test_hash_table_get_missing_key },
        { "contains",                   test_hash_table_contains },
        { "invalid_input",              test_hash_table_invalid_input },
    };

    const TestCase trie_tests[] = {
        { "insert_and_search",          test_trie_insert_and_search },
        { "starts_with",                test_trie_starts_with },
        { "duplicate_insert",           test_trie_duplicate_insert_does_not_double_count },
        { "rejects_non_letters",        test_trie_rejects_non_letters },
    };

    const TestCase tokenizer_tests[] = {
        { "basic_counts",               test_tokenizer_basic_counts },
        { "filters_stopwords",          test_tokenizer_filters_stopwords },
        { "filters_short_words",        test_tokenizer_filters_short_words },
        { "missing_file",               test_tokenizer_missing_file },
    };

    const TestCase term_vector_tests[] = {
        { "add_and_get",                test_term_vector_add_and_get },
        { "grows_past_capacity",        test_term_vector_grows_past_initial_capacity },
        { "sort_desc",                  test_term_vector_sort_desc },
    };

    const TestCase tfidf_tests[] = {
        { "common_vs_rare_word",        test_tfidf_common_word_scores_lower_than_rare_word },
        { "word_in_every_doc_is_zero",  test_tfidf_word_in_every_doc_scores_zero },
    };

    const TestCase cosine_tests[] = {
        { "identical_vectors",          test_cosine_similarity_identical_vectors },
        { "no_overlap",                 test_cosine_similarity_no_overlap },
        { "partial_overlap",            test_cosine_similarity_partial_overlap_between_zero_and_one },
        { "empty_vector",                test_cosine_similarity_empty_vector },
    };

    const TestCase pdf_tests[] = {
        { "is_pdf",                     test_pdf_converter_is_pdf },
        { "rejects_missing_file",       test_pdf_converter_rejects_missing_file },
        { "rejects_invalid_input",      test_pdf_converter_rejects_invalid_input },
    };

    const TestCase matching_tests[] = {
        { "threshold_classification",   test_matching_service_threshold_classification },
        { "invalid_input",              test_matching_service_invalid_input },
    };

    int ok = 1;
    ok &= add_tests(hash_suite, hash_tests, sizeof(hash_tests) / sizeof(hash_tests[0]));
    ok &= add_tests(trie_suite, trie_tests, sizeof(trie_tests) / sizeof(trie_tests[0]));
    ok &= add_tests(tokenizer_suite, tokenizer_tests, sizeof(tokenizer_tests) / sizeof(tokenizer_tests[0]));
    ok &= add_tests(term_vector_suite, term_vector_tests, sizeof(term_vector_tests) / sizeof(term_vector_tests[0]));
    ok &= add_tests(tfidf_suite, tfidf_tests, sizeof(tfidf_tests) / sizeof(tfidf_tests[0]));
    ok &= add_tests(cosine_suite, cosine_tests, sizeof(cosine_tests) / sizeof(cosine_tests[0]));
    ok &= add_tests(pdf_suite, pdf_tests, sizeof(pdf_tests) / sizeof(pdf_tests[0]));
    ok &= add_tests(matching_suite, matching_tests, sizeof(matching_tests) / sizeof(matching_tests[0]));

    if (!ok) {
        CU_cleanup_registry();
        return CU_get_error();
    }

    CU_basic_set_mode(CU_BRM_VERBOSE);
    CU_basic_run_tests();

    unsigned int failures = CU_get_number_of_failures();
    CU_cleanup_registry();

    return (failures == 0) ? 0 : 1;
}
