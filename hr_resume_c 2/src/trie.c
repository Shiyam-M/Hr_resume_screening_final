#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "trie.h"

static TrieNode *trie_node_create(void) {
    TrieNode *node = calloc(1, sizeof(TrieNode));
    return node; /* all children NULL, is_end_of_word 0 via calloc */
}

Trie *trie_create(void) {
    Trie *trie = malloc(sizeof(Trie));
    if (!trie) {
        return NULL;
    }
    trie->root = trie_node_create();
    if (!trie->root) {
        free(trie);
        return NULL;
    }
    trie->word_count = 0;
    return trie;
}

static int char_index(char c) {
    if (c >= 'a' && c <= 'z') {
        return c - 'a';
    }
    if (c >= 'A' && c <= 'Z') {
        return c - 'A';
    }
    return -1;
}

error_t trie_insert(Trie *trie, const char *word) {
    if (!trie || !word || word[0] == '\0') {
        return ERROR_INVALID_INPUT;
    }

    TrieNode *current = trie->root;
    for (const char *p = word; *p; p++) {
        int idx = char_index(*p);
        if (idx < 0) {
            return ERROR_INVALID_INPUT; /* only a-z / A-Z supported */
        }
        if (!current->children[idx]) {
            current->children[idx] = trie_node_create();
            if (!current->children[idx]) {
                return ERROR_MEMORY;
            }
        }
        current = current->children[idx];
    }

    if (!current->is_end_of_word) {
        current->is_end_of_word = 1;
        trie->word_count++;
    }
    return SUCCESS;
}

static const TrieNode *walk(const Trie *trie, const char *str) {
    const TrieNode *current = trie->root;
    for (const char *p = str; *p; p++) {
        int idx = char_index(*p);
        if (idx < 0 || !current->children[idx]) {
            return NULL;
        }
        current = current->children[idx];
    }
    return current;
}

int trie_search(const Trie *trie, const char *word) {
    if (!trie || !word) {
        return 0;
    }
    const TrieNode *node = walk(trie, word);
    return node && node->is_end_of_word;
}

int trie_starts_with(const Trie *trie, const char *prefix) {
    if (!trie || !prefix) {
        return 0;
    }
    return walk(trie, prefix) != NULL;
}

size_t trie_size(const Trie *trie) {
    return trie ? trie->word_count : 0;
}

static void trie_node_destroy(TrieNode *node) {
    if (!node) {
        return;
    }
    for (int i = 0; i < TRIE_ALPHABET_SIZE; i++) {
        trie_node_destroy(node->children[i]);
    }
    free(node);
}

void trie_destroy(Trie *trie) {
    if (!trie) {
        return;
    }
    trie_node_destroy(trie->root);
    free(trie);
}
