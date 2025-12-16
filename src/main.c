#include "tracker.h"

void test_malloc_free(void)
{
    printf("\n=== Running test_malloc_free ===\n");
    void* p = malloc(128);
    if (p)
    {
        printf("Allocated 128 bytes at %p\n", p);
        free(p);
        printf("Freed %p\n", p);
    }
    else
    {
        printf("Malloc failed!\n");
    }
}

void test_calloc_free(void)
{
    printf("\n=== Running test_calloc_free ===\n");
    void* p = calloc(4, 32);
    if (p)
    {
        printf("Calloc'd 4*32 bytes at %p\n", p);
        free(p);
        printf("Freed %p\n", p);
    }
    else
    {
        printf("Calloc failed!\n");
    }
}

void test_leak(void)
{
    printf("\n=== Running test_leak ===\n");
    void* p = malloc(64);
    if (p)
    {
        printf("Allocated 64 bytes at %p (intentionally leaking)\n", p);
    }
}

int main(void)
{
    if (setup_globals() != SUCCESS)
    {
        fprintf(stderr, "Failed setting up globals! Can't recover!");
        return -1;
    }

    test_malloc_free();
    test_calloc_free();
    test_leak();

    printf("\n=== Generating Summary ===\n");
    generate_alloc_summary();
    return 0;
}
