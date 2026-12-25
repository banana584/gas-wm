#include "../../include/allocators/malloc.h"

static bool initialized = false;
static gas_allocator_malloc_table table = {0};
static gas_allocator_heap heap = {0};

/*
static size_t bin_sizes[GAS_ALLOCATOR_NUM_BINS - 1] = {
    32, 64, 128, 256, 512, 1024
};
*/

static int get_bin(size_t size) {
    if (size <= 32) return 0;
    if (size <= 64) return 1;
    if (size <= 128) return 2;
    if (size <= 256) return 3;
    if (size <= 512) return 4;
    if (size <= 1024) return 5;
    return 6;
}

static int init() {
    size_t heap_size = 4096;

    heap = gas_allocator_create_heap(heap_size);

    for (size_t i = 0; i < GAS_ALLOCATOR_NUM_BINS; i++) {
	table.lists[i] = NULL;
    }

    size_t block_size = heap_size - ((sizeof(gas_allocator_heap_block) + sizeof(gas_allocator_heap_block_footer)) * GAS_ALLOCATOR_NUM_BINS);
    block_size /= GAS_ALLOCATOR_NUM_BINS;

    char* ptr = (char*)heap.mem;
    for (size_t i = 0; i < GAS_ALLOCATOR_NUM_BINS; i++) {
	gas_allocator_heap_block* block = (gas_allocator_heap_block*)ptr;
	ptr += sizeof(gas_allocator_heap_block) + block_size;
	gas_allocator_heap_block_footer* footer = (gas_allocator_heap_block_footer*)ptr;
	ptr += sizeof(gas_allocator_heap_block_footer);

	block->size = block_size;
	block->free = true;
	block->next = NULL;
	block->prev = NULL;

	footer->size = block->size;
	footer->free = block->free;

	table.lists[i] = block;
    }

    initialized = true;

    return 0;
}

static void place_in_list(gas_allocator_heap_block* block) {
    int bin = get_bin(block->size);

    if (block->prev) block->prev->next = NULL;
    if (block->next) block->next->prev = NULL;

    block->prev = NULL;

    block->next = table.lists[bin];
    if (table.lists[bin]) table.lists[bin]->prev = block;
    table.lists[bin] = block;
}

void* malloc(size_t size) {
    if (size == 0) return NULL;

    if (!initialized) init();

    int bin = get_bin(size);

    gas_allocator_heap_block* block = NULL;
    for (size_t i = bin; i < GAS_ALLOCATOR_NUM_BINS; i++) {
	if (block) break;
	block = table.lists[i];
    }

    if (!block) {
	errno = ENOMEM;
	return NULL;
    }

    gas_allocator_heap_block_footer* footer = (gas_allocator_heap_block_footer*)((char*)block + sizeof(gas_allocator_heap_block) + block->size);

    size_t old_size = block->size;

    block->size = size;
    block->free = false;

    footer->size = block->size;
    footer->free = block->free;

    if (block->next) block->next->prev = NULL;
    
    table.lists[bin] = block->next;

    block->next = NULL;

    gas_allocator_heap_block* new = (gas_allocator_heap_block*)((char*)block + sizeof(gas_allocator_heap_block) + sizeof(gas_allocator_heap_block_footer) + block->size);

    new->size = old_size - block->size - sizeof(gas_allocator_heap_block) - sizeof(gas_allocator_heap_block_footer);
    new->free = true;

    gas_allocator_heap_block_footer* new_footer = (gas_allocator_heap_block_footer*)((char*)new + sizeof(gas_allocator_heap_block) + new->size);

    new_footer->size = new->size;
    new_footer->free = new->free;

    place_in_list(new);

    return (void*)((char*)block + sizeof(gas_allocator_heap_block));
}

void* calloc(size_t n, size_t size) {
    if (size != 0 && n > SIZE_MAX / size) return NULL;

    void* mem = malloc(n * size);

    if (!mem) return NULL;

    memset(mem, 0, n * size);

    return mem;
}

void* realloc(void* p, size_t size) {
    gas_allocator_heap_block* block = (gas_allocator_heap_block*)((char*)p - sizeof(gas_allocator_heap_block));
    gas_allocator_heap_block_footer* footer = (gas_allocator_heap_block_footer*)((char*)p + block->size);

    gas_allocator_heap_block* right = (gas_allocator_heap_block*)((char*)footer + sizeof(gas_allocator_heap_block_footer));
    gas_allocator_heap_block_footer* right_footer = (gas_allocator_heap_block_footer*)((char*)right + right->size + sizeof(gas_allocator_heap_block));
    if (right->free) {
	block->size = size;
	footer = (gas_allocator_heap_block_footer*)((char*) p + block->size);

	footer->size = block->size;

	gas_allocator_heap_block* moved_right = (gas_allocator_heap_block*)((char*)footer + sizeof(gas_allocator_heap_block_footer));
	memmove(moved_right, right, sizeof(gas_allocator_heap_block));
	right = moved_right;

	right_footer->size = right->size;

	place_in_list(right);

	return p;
    } else {
	void* new = malloc(size);

	if (!new) return NULL;

	size_t new_size = block->size < size ? block->size : size;
	memcpy(new, p, new_size);
	free(p);

	return new;
    }
}

void free(void* p) {
    if (!p) return;

    gas_allocator_heap_block* block = (gas_allocator_heap_block*)((char*)p - sizeof(gas_allocator_heap_block));
    gas_allocator_heap_block_footer* footer = (gas_allocator_heap_block_footer*)((char*)block + sizeof(gas_allocator_heap_block) + block->size);

    block->free = true;
    footer->free = block->free;

    gas_allocator_heap_block_footer* left = (gas_allocator_heap_block_footer*)((char*)block - sizeof(gas_allocator_heap_block_footer));
    gas_allocator_heap_block* right = (gas_allocator_heap_block*)((char*)block + sizeof(gas_allocator_heap_block) + sizeof(gas_allocator_heap_block_footer) + block->size);

    if ((char*)left >= (char*)heap.mem && left->free) {
	gas_allocator_heap_block* left_head = (gas_allocator_heap_block*)((char*)left - sizeof(gas_allocator_heap_block) - left->size);

	left_head->size += block->size + sizeof(gas_allocator_heap_block) + sizeof(gas_allocator_heap_block_footer);

	if (left_head->next) left_head->next->prev = NULL;
	if (left_head->prev) left_head->prev->next = NULL;

	left_head->next = NULL;
	left_head->prev = NULL;

	block = left_head;

	footer->size = block->size;
    }

    if ((char*)right <= (char*)heap.mem + heap.size && right->free) {
	block->size += right->size + sizeof(gas_allocator_heap_block) + sizeof(gas_allocator_heap_block_footer);
	footer = (gas_allocator_heap_block_footer*)((char*)block + sizeof(gas_allocator_heap_block) + block->size);

	footer->size = block->size;

	if (right->next) right->next->prev = NULL;
	if (right->prev) right->prev->next = NULL;

	right->next = NULL;
	right->prev = NULL;
    }

    place_in_list(block);
}
