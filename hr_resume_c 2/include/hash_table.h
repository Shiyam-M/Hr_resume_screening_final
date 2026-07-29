#ifndef HASH_TABLE_H
#define HASH_TABLE_H

#include <stddef.h>
#include "common.h"

/* ---------------------------------------------------------
 * Generic string -> int hash table (separate chaining).
 * Used to store word frequency counts per resume, and can be
 * reused anywhere a "word -> count" map is needed
 * (e.g. document frequency counts for TF-IDF).
 * --------------------------------------------------------- */

typedef struct HashNode {
    char *key;
    int value;
    struct HashNode *next;
} HashNode;

typedef struct {
    HashNode **buckets;
    size_t bucket_count;
    size_t entry_count;
} HashTable;

/* Create a hash table with the given number of buckets.
 * Returns NULL on allocation failure. */
HashTable *hash_table_create(size_t bucket_count);

/* Increment (or insert with value=1) the count for `key`.
 * Returns SUCCESS, ERROR_INVALID_INPUT, or ERROR_MEMORY. */
error_t hash_table_increment(HashTable *table, const char *key);

/* Set the value for `key` explicitly (inserts if absent). */
error_t hash_table_set(HashTable *table, const char *key, int value);

/* Look up the value for `key`.
 * Returns SUCCESS and fills *out_value, or ERROR_NOT_FOUND. */
error_t hash_table_get(const HashTable *table, const char *key, int *out_value);

/* Returns 1 if key exists, 0 otherwise. */
int hash_table_contains(const HashTable *table, const char *key);

/* Number of distinct keys currently stored. */
size_t hash_table_size(const HashTable *table);

/* Iterate every (key, value) pair, calling `callback` for each.
 * `user_data` is passed through unchanged, useful for accumulating
 * results (e.g. building a sortable array for top-N extraction). */
typedef void (*hash_table_visit_fn)(const char *key, int value, void *user_data);
void hash_table_for_each(const HashTable *table, hash_table_visit_fn callback, void *user_data);

/* Free all nodes, keys, the bucket array, and the table itself. */
void hash_table_destroy(HashTable *table);

#endif /* HASH_TABLE_H */
