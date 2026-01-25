/*
 * custom_allocator.h
 * Memory allocator for fixed-size blocks (15 and 180 bytes)
 */

#ifndef CUSTOM_ALLOCATOR_H
#define CUSTOM_ALLOCATOR_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BLOCK_SIZE_SMALL    15
#define BLOCK_SIZE_LARGE    180

#ifndef POOL_SIZE_SMALL
#define POOL_SIZE_SMALL     64
#endif

#ifndef POOL_SIZE_LARGE
#define POOL_SIZE_LARGE     32
#endif

/* Init/deinit */
int allocator_init(void);
void allocator_deinit(void);

/* Alloc/free */
void* custom_malloc(size_t size);
void custom_free(void* ptr);

/* Utils */
void allocator_get_stats(size_t* small_used, size_t* small_total,
                         size_t* large_used, size_t* large_total);
int allocator_owns(void* ptr);

#ifdef __cplusplus
}
#endif

#endif /* CUSTOM_ALLOCATOR_H */
