/*
 * custom_allocator.c
 * Fixed-size memory allocator using bitmap for block tracking
 */

#include "../include/custom_allocator.h"
#include <stdint.h>

/* Internal constants */
#define BITS_PER_WORD       8
#define BITMAP_SIZE(n)      (((n) + BITS_PER_WORD - 1) / BITS_PER_WORD)
#define BLOCK_HEADER_SIZE   1
#define SMALL_BLOCK_TOTAL   (BLOCK_SIZE_SMALL + BLOCK_HEADER_SIZE)
#define LARGE_BLOCK_TOTAL   (BLOCK_SIZE_LARGE + BLOCK_HEADER_SIZE)
#define POOL_ID_SMALL       0x55
#define POOL_ID_LARGE       0xAA

/* Memory pools */
static uint8_t g_pool_small[POOL_SIZE_SMALL * SMALL_BLOCK_TOTAL];
static uint8_t g_pool_large[POOL_SIZE_LARGE * LARGE_BLOCK_TOTAL];

/* Bitmaps: bit=1 means block is used */
static uint8_t g_bitmap_small[BITMAP_SIZE(POOL_SIZE_SMALL)];
static uint8_t g_bitmap_large[BITMAP_SIZE(POOL_SIZE_LARGE)];

static uint8_t g_initialized = 0;
static size_t g_small_used_count = 0;
static size_t g_large_used_count = 0;

/* Bitmap helpers */
static void bitmap_set(uint8_t* bitmap, size_t index)
{
    size_t byte_idx = index / BITS_PER_WORD;
    uint8_t bit_idx = (uint8_t)(index % BITS_PER_WORD);
    bitmap[byte_idx] |= (uint8_t)(1U << bit_idx);
}

static void bitmap_clear(uint8_t* bitmap, size_t index)
{
    size_t byte_idx = index / BITS_PER_WORD;
    uint8_t bit_idx = (uint8_t)(index % BITS_PER_WORD);
    bitmap[byte_idx] &= (uint8_t)~(1U << bit_idx);
}

static int bitmap_test(const uint8_t* bitmap, size_t index)
{
    size_t byte_idx = index / BITS_PER_WORD;
    uint8_t bit_idx = (uint8_t)(index % BITS_PER_WORD);
    return (bitmap[byte_idx] & (1U << bit_idx)) != 0;
}

static size_t bitmap_find_free(const uint8_t* bitmap, size_t max_blocks)
{
    size_t i;
    
    for (i = 0; i < max_blocks; i++) {
        if (!bitmap_test(bitmap, i)) {
            return i;
        }
    }
    
    return max_blocks;
}

static void mem_zero(void* ptr, size_t size)
{
    uint8_t* p = (uint8_t*)ptr;
    size_t i;
    for (i = 0; i < size; i++) {
        p[i] = 0;
    }
}

static uint8_t* get_small_block_ptr(size_t index)
{
    return &g_pool_small[index * SMALL_BLOCK_TOTAL];
}

static uint8_t* get_large_block_ptr(size_t index)
{
    return &g_pool_large[index * LARGE_BLOCK_TOTAL];
}

/* Get block index from user pointer */
static size_t get_small_block_index(const void* ptr)
{
    const uint8_t* block_start = (const uint8_t*)ptr - BLOCK_HEADER_SIZE;
    ptrdiff_t offset;

    if (block_start < g_pool_small || 
        block_start >= (g_pool_small + sizeof(g_pool_small))) {
        return POOL_SIZE_SMALL;
    }

    offset = block_start - g_pool_small;
    if (offset % SMALL_BLOCK_TOTAL != 0) {
        return POOL_SIZE_SMALL;
    }

    return (size_t)offset / SMALL_BLOCK_TOTAL;
}

static size_t get_large_block_index(const void* ptr)
{
    const uint8_t* block_start = (const uint8_t*)ptr - BLOCK_HEADER_SIZE;
    ptrdiff_t offset;

    if (block_start < g_pool_large || 
        block_start >= (g_pool_large + sizeof(g_pool_large))) {
        return POOL_SIZE_LARGE;
    }

    offset = block_start - g_pool_large;
    if (offset % LARGE_BLOCK_TOTAL != 0) {
        return POOL_SIZE_LARGE;
    }

    return (size_t)offset / LARGE_BLOCK_TOTAL;
}

/* Public API */

int allocator_init(void)
{
    if (g_initialized) {
        return 0;
    }

    mem_zero(g_bitmap_small, sizeof(g_bitmap_small));
    mem_zero(g_bitmap_large, sizeof(g_bitmap_large));
    mem_zero(g_pool_small, sizeof(g_pool_small));
    mem_zero(g_pool_large, sizeof(g_pool_large));

    g_small_used_count = 0;
    g_large_used_count = 0;
    g_initialized = 1;
    return 0;
}

void allocator_deinit(void)
{
    g_initialized = 0;
    g_small_used_count = 0;
    g_large_used_count = 0;
}

void* custom_malloc(size_t size)
{
    uint8_t* block;
    size_t index;

    if (!g_initialized || size == 0) {
        return (void*)0;
    }

    if (size <= BLOCK_SIZE_SMALL) {
        index = bitmap_find_free(g_bitmap_small, POOL_SIZE_SMALL);
        if (index >= POOL_SIZE_SMALL) {
            return (void*)0;
        }
        bitmap_set(g_bitmap_small, index);
        g_small_used_count++;
        block = get_small_block_ptr(index);
        block[0] = POOL_ID_SMALL;
        return (void*)(block + BLOCK_HEADER_SIZE);

    } else if (size <= BLOCK_SIZE_LARGE) {
        index = bitmap_find_free(g_bitmap_large, POOL_SIZE_LARGE);
        if (index >= POOL_SIZE_LARGE) {
            return (void*)0;
        }
        bitmap_set(g_bitmap_large, index);
        g_large_used_count++;
        block = get_large_block_ptr(index);
        block[0] = POOL_ID_LARGE;
        return (void*)(block + BLOCK_HEADER_SIZE);
    }

    return (void*)0;
}

void custom_free(void* ptr)
{
    uint8_t* block;
    uint8_t pool_id;
    size_t index;

    if (ptr == (void*)0 || !g_initialized) {
        return;
    }

    block = (uint8_t*)ptr - BLOCK_HEADER_SIZE;
    pool_id = block[0];

    if (pool_id == POOL_ID_SMALL) {
        index = get_small_block_index(ptr);
        if (index < POOL_SIZE_SMALL && bitmap_test(g_bitmap_small, index)) {
            bitmap_clear(g_bitmap_small, index);
            g_small_used_count--;
            block[0] = 0;
        }
    } else if (pool_id == POOL_ID_LARGE) {
        index = get_large_block_index(ptr);
        if (index < POOL_SIZE_LARGE && bitmap_test(g_bitmap_large, index)) {
            bitmap_clear(g_bitmap_large, index);
            g_large_used_count--;
            block[0] = 0;
        }
    }
}

void allocator_get_stats(size_t* small_used, size_t* small_total,
                         size_t* large_used, size_t* large_total)
{
    if (small_used) *small_used = g_small_used_count;
    if (small_total) *small_total = POOL_SIZE_SMALL;
    if (large_used) *large_used = g_large_used_count;
    if (large_total) *large_total = POOL_SIZE_LARGE;
}

int allocator_owns(void* ptr)
{
    uint8_t* block;
    uint8_t pool_id;
    size_t index;

    if (ptr == (void*)0 || !g_initialized) {
        return 0;
    }
    
    block = (uint8_t*)ptr - BLOCK_HEADER_SIZE;
    pool_id = block[0];
    
    if (pool_id == POOL_ID_SMALL) {
        index = get_small_block_index(ptr);
        return (index < POOL_SIZE_SMALL) ? 1 : 0;
        
    } else if (pool_id == POOL_ID_LARGE) {
        index = get_large_block_index(ptr);
        return (index < POOL_SIZE_LARGE) ? 1 : 0;
    }
    
    return 0;
}
