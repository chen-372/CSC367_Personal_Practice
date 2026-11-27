// ------------
// This code is provided solely for the personal and private use of
// students taking the CSC367H5 course at the University of Toronto.
// Copying for purposes other than this use is expressly prohibited.
// All forms of distribution of this code, whether as given or with
// any changes, are expressly prohibited.
//
// Authors: Bogdan Simion, Alexey Khrabrov
//
// All of the files in this directory and all subdirectories are:
// Copyright (c) 2025 Bogdan Simion
// -------------

#include <assert.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include "hash.h"

// Hash function to map keys to bucket indices
static int hash(int key, int size) {
    assert(key >= 0);
    assert(size > 0);
    return key % size;
}

static bool is_prime(int n)
{
	assert(n > 0);
	for (int i = 2; i <= sqrt(n); i++) {
		if (n % i == 0) return false;
	}
	return true;
}

// Get the smallest prime number that is not less than n (for hash table size computation)
int next_prime(int n)
{
	for (int i = n; ; i++) {
		if (is_prime(i)) return i;
	}
	assert(false);
	return 0;
}

// Create a hash table with 'size' buckets
hash_table_t *hash_create(int size) {
    assert(size > 0);
    hash_table_t *table = malloc(sizeof(hash_table_t));
    if (!table) return NULL;
    
    table->size = size;
    table->buckets = malloc(size * sizeof(bucket_t));
    if (!table->buckets) {
        free(table);
        return NULL;
    }

    // Initialize each bucket with a NULL head
    for (int i = 0; i < size; i++) {
        table->buckets[i].head = NULL;
    }
    
    return table;
}

// Destroy the hash table and free all memory
void hash_destroy(hash_table_t *table) {
    for (int i = 0; i < table->size; i++) {
        hash_entry_t *entry = table->buckets[i].head;
        while (entry) {
            hash_entry_t *next = entry->next;
            free(entry);
            entry = next;
        }
    }
    free(table->buckets);
    free(table);
}

// Retrieve a value from the hash table based on the key
int hash_get(hash_table_t *table, int key) {
    int bucket_index = hash(key, table->size);
    bucket_t *bucket = &table->buckets[bucket_index];
    hash_entry_t *entry = bucket->head;

    while (entry) {
        if (entry->key == key) {
            return entry->value;
        }
        entry = entry->next;
    }

    return -1; // Key not found
}

// Insert a key-value pair into the hash table
int hash_put(hash_table_t *table, int key, int value) {
    int bucket_index = hash(key, table->size);
    bucket_t *bucket = &table->buckets[bucket_index];

    // Check if key already exists, update value if found
    hash_entry_t *entry = bucket->head;
    while (entry) {
        if (entry->key == key) {
            entry->value = value;
            return 0; // Success
        }
        entry = entry->next;
    }

    // Key not found, create a new entry
    hash_entry_t *new_entry = malloc(sizeof(hash_entry_t));
    if (!new_entry) {
        return -1;
    }
    
    new_entry->key = key;
    new_entry->value = value;
    new_entry->next = bucket->head;
    bucket->head = new_entry;

    return 0; // Success
}

// Print statistics of the hash table (e.g., number of entries in each bucket)
void hash_print_stats(hash_table_t *table) {
    for (int i = 0; i < table->size; i++) {
        int count = 0;
        hash_entry_t *entry = table->buckets[i].head;
        while (entry) {
            count++;
            entry = entry->next;
        }
        printf("Bucket %d: %d entries\n", i, count);
    }
}
