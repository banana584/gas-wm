#include "../../include/allocators/heap.h"

gas_allocator_heap gas_allocator_create_heap(const size_t size) {
    gas_allocator_heap heap = { .size = size };

    heap.mem = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);

    return heap;
}

void gas_allocator_delete_heap(gas_allocator_heap* heap) {
    munmap(heap->mem, heap->size);
}
