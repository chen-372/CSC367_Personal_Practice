// ------------
// This code is provided solely for the personal and private use of
// students taking the CSC367H5 course at the University of Toronto.
// Copying for purposes other than this use is expressly prohibited.
// All forms of distribution of this code, whether as given or with
// any changes, are expressly prohibited.
//
// Authors: Bogdan Simion, Alexey Khrabrov
//
// All of the files in this directory and all subdirectories are: Copyright (c) 2025 Bogdan Simion
// -------------

// So that it does asserts even with -DNDEBUG
#ifdef NDEBUG
#undef NDEBUG
#endif

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>

#include "hash.h"


static const size_t hash_size = 1009;

static void put_get(hash_table_t *hash)//1
{
	hash_put(hash, 123, 321);
	int v = hash_get(hash, 123);
	assert(v == 321);
}

static void put_get_wrong_key(hash_table_t *hash)//2
{
	hash_put(hash, 123, 321);
	int v = hash_get(hash, 321);
	assert(v == -1);
}

static void get_empty_table(hash_table_t *hash)//3
{
	int v = hash_get(hash, 123);
	assert(v == -1);
}

static void collisions(hash_table_t *hash)//4
{
	srandom(time(NULL));
	int shift = random() + 1;

	int count = hash_size * 100;
	for (int i = 0; i < count; i++) {
		hash_put(hash, i, i + shift);
	}
	for (int i = 0; i < count; i++) {
		int v = hash_get(hash, i);
		assert(v == i + shift);
	}
}

static void rr_collisions(hash_table_t *hash) // 5
{
	assert(hash != NULL);

	int max_key = hash_size + 1;
	int *expected_val = malloc(hash_size * sizeof(int));
	int write_op_count = max_key * 2;

	memset(expected_val, -1, hash_size * sizeof(int));

	for (int i = 0; i < write_op_count; i++) {
		int key = i % max_key;
		if (hash_put(hash, key, i) != 0) {
			fprintf(stderr, "rr_collisions: hash_put(%d, %d) failed\n", key, i);
			assert(0);
		}
		expected_val[key] = i;
	}

	for (int i = 0; i < max_key; i++) {
		int value = hash_get(hash, i);
		if ((value != expected_val[i]) && (value != -1)) {
			fprintf(stderr, "rr_collisions: hash_get(%d) returned %d, expected %d or -1\n", i, value, expected_val[i]);
			assert(0);
		}
	}
}

//...


static void (*test_cases[])(hash_table_t*) = {
	put_get,//1
	put_get_wrong_key,//2
	get_empty_table,//3
	collisions,//4
	rr_collisions,
	//...
};

int main()
{
	for (int i = 0; i < sizeof(test_cases) / sizeof(test_cases[0]); i++) {
		hash_table_t *hash = hash_create(hash_size);
		assert(hash != 0);
		test_cases[i](hash);
		hash_destroy(hash);
		printf("Test case %d successful\n", i + 1);
	}

	printf("All test cases successful\n");
	return 0;
}
