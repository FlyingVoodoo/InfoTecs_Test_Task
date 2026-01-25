/**
 * @file main.c
 * @brief Демонстрационные тесты
 */

#include "../include/custom_allocator.h"
#include <stdio.h>
#include <string.h>

static void print_stats(void)
{
    size_t small_used, small_total, large_used, large_total;
    
    allocator_get_stats(&small_used, &small_total, &large_used, &large_total);
    
    printf("  Small blocks: %zu/%zu, Large blocks: %zu/%zu\n\n",
           small_used, small_total, large_used, large_total);
}

static void test_basic(void)
{
    void* p1;
    void* p2;
    void* p3;
    
    printf("[Test 1] Basic alloc/free\n");
    
    p1 = custom_malloc(10);
    p2 = custom_malloc(100);
    p3 = custom_malloc(15);
    
    printf("  malloc(10)=%p, malloc(100)=%p, malloc(15)=%p\n", p1, p2, p3);
    print_stats();
    
    custom_free(p1);
    custom_free(p2);
    custom_free(p3);
    
    printf("  After free:\n");
    print_stats();
}

static void test_exhaustion(void)
{
    void* ptrs[POOL_SIZE_SMALL + 5];
    size_t i;
    size_t count = 0;
    
    printf("[Test 2] Pool exhaustion\n");
    
    for (i = 0; i < POOL_SIZE_SMALL + 5; i++) {
        ptrs[i] = custom_malloc(10);
        if (ptrs[i]) count++;
    }
    
    printf("  Requested %d, got %zu\n", POOL_SIZE_SMALL + 5, count);
    print_stats();
    
    for (i = 0; i < POOL_SIZE_SMALL + 5; i++) {
        custom_free(ptrs[i]);
    }
    
    printf("  After free:\n");
    print_stats();
}

static void test_oversize(void)
{
    void* p;
    
    printf("[Test 3] Oversize request\n");
    
    p = custom_malloc(200);
    printf("  malloc(200)=%p (expect NULL)\n", p);
    
    p = custom_malloc(1000);
    printf("  malloc(1000)=%p (expect NULL)\n\n", p);
}

static void test_reuse(void)
{
    void* p1;
    void* p2;
    
    printf("[Test 4] Block reuse\n");
    
    p1 = custom_malloc(10);
    printf("  First alloc: %p\n", p1);
    
    custom_free(p1);
    
    p2 = custom_malloc(10);
    printf("  Second alloc: %p\n", p2);
    printf("  Same address: %s\n\n", (p1 == p2) ? "yes" : "no");
    
    custom_free(p2);
}

static void test_write(void)
{
    char* buf;
    
    printf("[Test 5] Write data\n");
    
    buf = (char*)custom_malloc(15);
    if (buf) {
        strcpy(buf, "Hello World!");
        printf("  Small buf: '%s'\n", buf);
        custom_free(buf);
    }
    
    buf = (char*)custom_malloc(180);
    if (buf) {
        strcpy(buf, "This is a longer string in a large block.");
        printf("  Large buf: '%s'\n\n", buf);
        custom_free(buf);
    }
}

static void test_free_null(void)
{
    printf("[Test 6] Free NULL\n");
    custom_free(NULL);
    printf("  OK\n\n");
}

static void test_owns(void)
{
    void* p;
    int x = 42;
    
    printf("[Test 7] Ownership check\n");
    
    p = custom_malloc(10);
    
    printf("  owns(allocated)=%d (expect 1)\n", allocator_owns(p));
    printf("  owns(stack var)=%d (expect 0)\n", allocator_owns(&x));
    printf("  owns(NULL)=%d (expect 0)\n\n", allocator_owns(NULL));
    
    custom_free(p);
}

int main(void)
{
    printf("\n=== Custom Allocator Demo ===\n");
    printf("Block sizes: 15 and 180 bytes\n\n");
    
    if (allocator_init() != 0) {
        printf("Init failed!\n");
        return 1;
    }
    
    printf("Allocator ready.\n");
    print_stats();
    
    test_basic();
    test_exhaustion();
    test_oversize();
    test_reuse();
    test_write();
    test_free_null();
    test_owns();
    
    printf("=== Final stats ===\n");
    print_stats();
    
    allocator_deinit();
    printf("Done.\n");
    
    return 0;
}
