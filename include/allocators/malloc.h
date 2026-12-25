#ifndef _GAS_INCLUDE_ALLOCATORS_MALLOC_H
#define _GAS_INCLUDE_ALLOCATORS_MALLOC_H

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <errno.h>
#include "heap.h"

/**
 * @def GAS_ALLOCATOR_NUM_BINS
 * @brief The amount of free lists used in a heap.
*/
#define GAS_ALLOCATOR_NUM_BINS 7

/**
 * @struct gas_allocator_malloc_table
 * @brief Table of each free list in the heap.
*/
typedef struct gas_allocator_malloc_table {
    /**< Array of free list starts. */
    gas_allocator_heap_block* lists[GAS_ALLOCATOR_NUM_BINS];
} gas_allocator_malloc_table;

/**
 * @brief Allocates memory of size bytes.
 *
 * @param[in] size The amount of memory to allocate in bytes.
 * @return The allocated memory, uninitialized.
*/
void* malloc(size_t size);

/**
 * @brief Allocated contiguous memory of n * size bytes. If there would be an overflow NULL is returned.
 *
 * @param[in] n The amount of elements allocated.
 * @param[in] size The size of each element allocated.
 * @return The allocated memory, set to 0.
*/
void* calloc(size_t n, size_t size);

/**
 * @brief Resizes a pointer created by my_malloc or my_calloc to a new size.
 *
 * @param[in] p A pointer allocated by malloc, freed on success and musn't be NULL.
 * @param[in] size The size to resize the memory to in bytes.
 * @return The resized memory, if this is NULL p is not freed.
*/
void* realloc(void* p, size_t size);

/**
 * @brief Deallocates memory from my_malloc, my_calloc or my_realloc.
 *
 * @param[in] p The memory to deallocate, may be NULL.
*/
void free(void* p);

#endif
