#ifndef _GAS_INCLUDE_ALLOCATORS_HEAP_H
#define _GAS_INCLUDE_ALLOCATORS_HEAP_H

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <sys/mman.h>

/**
 * @struct gas_allocator_heap
 * @brief A heap using memory comming from mmap.
*/
typedef struct gas_allocator_heap {
    /**< Memory from mmap. */
    void* mem;
    /**< Size of memory from mmap. */
    size_t size;
} gas_allocator_heap;

/**
 * @struct gas_allocator_heap_block
 * @brief The header for a block of memory in a heap.
*/
typedef struct gas_allocator_heap_block {
    /**< The size of the block in bytes, not including header or footer. */
    size_t size;
    /**< True if the block is free, false if the block is allocated. */
    bool free;

    /**< Next free block in the chain. */
    struct gas_allocator_heap_block* next;
    /**< Previous free block in the chain. */
    struct gas_allocator_heap_block* prev;
} gas_allocator_heap_block;

/**
 * @struct gas_allocator_heap_block_footer
 * @brief The footer for a block of memory in a heap.
*/
typedef struct gas_allocator_heap_block_footer {
    /**< The size of the block in bytes, not including header or footer. */
    size_t size;
    /**< True if the block is free, false if the block is allocated. */
    bool free;
} gas_allocator_heap_block_footer;

/**
 * @brief Creates a heap with mmap.
 *
 * @param[in] The amount of memory to allocate for the heap in bytes.
 * @return The created heap with memory of size bytes.
*/
gas_allocator_heap gas_allocator_create_heap(const size_t size);

/**
 * @brief Deletes a heap.
 *
 * @param[in] heap The heap to delete.
*/
void gas_allocator_delete_heap(gas_allocator_heap* heap);

#endif
