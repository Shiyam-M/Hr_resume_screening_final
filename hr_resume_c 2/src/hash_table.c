#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include "hash_table.h"

/* djb2 string hash — fast, well-distributed, standard choice for
 * word-frequency style hash tables. */
static unsigned long hash_string(const char *str) {
    unsigned long hash = 5381;
    int c;
    while ((c = (unsigned char)*str++)) {
        hash = ((hash << 5) + hash) + (unsigned long)c; /* hash * 33 + c */
    }
    return hash;
}

HashTable *hash_table_create(size_t bucket_count) {
    if (bucket_count == 0) {
        bucket_count = 101; /* sensible prime default */
    }

    HashTable *table = malloc(sizeof(HashTable));
    if (!table) {
        return NULL;
    }

    table->buckets = calloc(bucket_count, sizeof(HashNode *));
    if (!table->buckets) {
        free(table);
        return NULL;
    }

    table->bucket_count = bucket_count;
    table->entry_count = 0;
    return table;
}

static HashNode *find_node(const HashTable *table, const char *key, size_t *out_index) {
    size_t index = hash_string(key) % table->bucket_count;
    if (out_index) {
        *out_index = index;
    }
    HashNode *node = table->buckets[index];
    while (node) {
        if (strcmp(node->key, key) == 0) {
            return node;
        }
        node = node->next;
    }
    return NULL;
}

error_t hash_table_increment(HashTable *table, const char *key) {
    if (!table || !key) {
        return ERROR_INVALID_INPUT;
    }

    size_t index;
    HashNode *existing = find_node(table, key, &index);
    if (existing) {
        existing->value++;
        return SUCCESS;
    }

    HashNode *node = malloc(sizeof(HashNode));
    if (!node) {
        return ERROR_MEMORY;
    }

    node->key = strdup(key);
    if (!node->key) {
        free(node);
        return ERROR_MEMORY;
    }

    node->value = 1;
    node->next = table->buckets[index];
    table->buckets[index] = node;
    table->entry_count++;
    return SUCCESS;
}

error_t hash_table_set(HashTable *table, const char *key, int value) {
    if (!table || !key) {
        return ERROR_INVALID_INPUT;
    }

    size_t index;
    HashNode *existing = find_node(table, key, &index);
    if (existing) {
        existing->value = value;
        return SUCCESS;
    }

    HashNode *node = malloc(sizeof(HashNode));
    if (!node) {
        return ERROR_MEMORY;
    }

    node->key = strdup(key);
    if (!node->key) {
        free(node);
        return ERROR_MEMORY;
    }

    node->value = value;
    node->next = table->buckets[index];
    table->buckets[index] = node;
    table->entry_count++;
    return SUCCESS;
}

error_t hash_table_get(const HashTable *table, const char *key, int *out_value) {
    if (!table || !key || !out_value) {
        return ERROR_INVALID_INPUT;
    }

    HashNode *node = find_node(table, key, NULL);
    if (!node) {
        return ERROR_NOT_FOUND;
    }

    *out_value = node->value;
    return SUCCESS;
}

int hash_table_contains(const HashTable *table, const char *key) {
    if (!table || !key) {
        return 0;
    }
    return find_node(table, key, NULL) != NULL;
}

size_t hash_table_size(const HashTable *table) {
    return table ? table->entry_count : 0;
}

void hash_table_for_each(const HashTable *table, hash_table_visit_fn callback, void *user_data) {
    if (!table || !callback) {
        return;
    }
    for (size_t i = 0; i < table->bucket_count; i++) {
        HashNode *node = table->buckets[i];
        while (node) {
            callback(node->key, node->value, user_data);
            node = node->next;
        }
    }
}

void hash_table_destroy(HashTable *table) {
    if (!table) {
        return;
    }
    for (size_t i = 0; i < table->bucket_count; i++) {
        HashNode *node = table->buckets[i];
        while (node) {
            HashNode *next = node->next;
            free(node->key);
            free(node);
            node = next;
        }
    }
    free(table->buckets);
    free(table);
}
