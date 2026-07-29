#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "tokenizer.h"

static const char *DEFAULT_STOPWORDS[] = {
    "a", "an", "the", "and", "or", "but", "of", "to", "in", "on", "at",
    "for", "with", "by", "from", "as", "is", "are", "was", "were", "be",
    "been", "being", "this", "that", "these", "those", "it", "its",
    "he", "she", "they", "we", "you", "i", "his", "her", "their", "our",
    "your", "have", "has", "had", "will", "would", "can", "could",
    "should", "may", "might", "not", "no", "do", "does", "did", "if",
    "so", "than", "then", "there", "here", "into", "about", "over",
    "such", "also", "using", "used", "use"
};
static const size_t DEFAULT_STOPWORDS_COUNT =
    sizeof(DEFAULT_STOPWORDS) / sizeof(DEFAULT_STOPWORDS[0]);

Trie *tokenizer_build_stopword_trie(void) {
    Trie *trie = trie_create();
    if (!trie) {
        return NULL;
    }
    for (size_t i = 0; i < DEFAULT_STOPWORDS_COUNT; i++) {
        error_t result = trie_insert(trie, DEFAULT_STOPWORDS[i]);
        if (result != SUCCESS) {
            /* Out of memory (or similarly fatal) while building a fixed,
             * known-good stopword list means the trie is unusable — fail
             * loudly here rather than silently returning a partial trie. */
            trie_destroy(trie);
            return NULL;
        }
    }
    return trie;
}

error_t tokenizer_process_text(const char *text, const Trie *stopwords,
                                HashTable *out_counts, int *out_total_tokens) {
    if (!text || !out_counts) {
        return ERROR_INVALID_INPUT;
    }

    char word[MAX_WORD_LEN];
    size_t wlen = 0;
    int total = 0;

    /* Walk the text one character at a time, accumulating runs of
     * alphabetic characters into `word`. Any other character (digit,
     * punctuation, whitespace) ends the current word. */
    for (const char *p = text; ; p++) {
        char c = *p;
        int is_letter = isalpha((unsigned char)c);

        if (is_letter && wlen < MAX_WORD_LEN - 1) {
            word[wlen++] = (char)tolower((unsigned char)c);
            continue;
        }

        if (wlen > 0) {
            word[wlen] = '\0';
            if (wlen >= 2 && !(stopwords && trie_search(stopwords, word))) {
                if (hash_table_increment(out_counts, word) == SUCCESS) {
                    total++;
                }
            }
            wlen = 0;
        }

        if (c == '\0') {
            break;
        }
    }

    if (out_total_tokens) {
        *out_total_tokens = total;
    }
    return SUCCESS;
}

error_t tokenizer_process_file(const char *file_path, const Trie *stopwords,
                                HashTable *out_counts, int *out_total_tokens) {
    if (!file_path || !out_counts) {
        return ERROR_INVALID_INPUT;
    }

    FILE *fp = fopen(file_path, "r");
    if (!fp) {
        return ERROR_FILE_NOT_FOUND;
    }

    if (fseek(fp, 0, SEEK_END) != 0) {
        fclose(fp);
        return ERROR_PARSE_FAILURE;
    }
    long size = ftell(fp);
    if (size < 0) {
        fclose(fp);
        return ERROR_PARSE_FAILURE;
    }
    rewind(fp);

    char *buffer = malloc((size_t)size + 1);
    if (!buffer) {
        fclose(fp);
        return ERROR_MEMORY;
    }

    size_t read = fread(buffer, 1, (size_t)size, fp);
    buffer[read] = '\0';
    fclose(fp);

    error_t result = tokenizer_process_text(buffer, stopwords, out_counts, out_total_tokens);
    free(buffer);
    return result;
}
