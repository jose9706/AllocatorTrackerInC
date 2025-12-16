#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <dlfcn.h>
#include <execinfo.h>
#include <unistd.h>

#define STB_DS_IMPLEMENTATION
#include "stb_ds.h"

#ifdef DEBUG
#define PRINT_STACK()                                                                                                  \
    do                                                                                                                 \
    {                                                                                                                  \
        void* callstack[128];                                                                                          \
        int frames = backtrace(callstack, 128);                                                                        \
        backtrace_symbols_fd(callstack, frames, STDOUT_FILENO);                                                        \
    } while (0)
#else
#define PRINT_STACK()
#endif

typedef enum _status
{
    SUCCESS = 0,
    FAILURE
} status;

typedef enum _allocationType
{
    MALLOC = 0,
    CALLOC,
    MAX_TYPE
} allocationType;

typedef struct _allocation
{
    char* allocatingMethod;
    allocationType type;
} allocation;

// Map to track allocation information --- Key is the address allocated on success.
typedef struct _allocMap
{
    void* key;
    allocation value;
} allocMap;

typedef struct _allocatorTracker
{
    size_t allocs;
    size_t frees;
    allocMap* map;
} allocatorTracker;

// ------------ Function pointers to real implementations ----------
typedef void* (*real_malloc_t)(size_t);
typedef void* (*real_calloc_t)(size_t, size_t);
typedef void (*real_free_t)(void*);

real_malloc_t real_malloc;
real_calloc_t real_calloc;
real_free_t real_free;

// ------------------------------------------------------------------

allocatorTracker tracker = {0};
const char* allocTypeStr[MAX_TYPE] = {"malloc", "calloc"};

void track_allocation(void* memory, allocationType type)
{
    void* callstack[128];
    int frames = backtrace(callstack, 128);
    char** strs = backtrace_symbols(callstack, frames);
    if (frames < 2)
    {
        fprintf(stderr, "Stacktrace too small... Skipping tracking!\n");
    }
    else
    {
        // TODO technically we need to free strs since backtrace_symbols allocates it for us....
        allocation temp = {.allocatingMethod = strs[2], .type = type};
#ifdef DEBUG
        allocMap* elem = hmgetp_null(tracker.map, memory);
        if (elem)
        {
            printf("Looks like we are trying to track an already allocated address %p... Updating it.\n", memory);
        }
#endif

        hmput(tracker.map, memory, temp);
#ifdef DEBUG
        printf("Tracking memory --- %p", memory);
#endif
    }
}

void untrack_allocation(void* memory)
{
    allocMap* elem = hmgetp_null(tracker.map, memory);
    if (!elem)
        printf("Looks like we are freeing or untracking an untracked piece of memory! %p\n", memory);
    else
    {
        int result = hmdel(tracker.map, memory);
        if (!result)
        {
            printf("Looks like we are freeing or untracking an untracked piece of memory! %p\n", memory);
        }
    }
}

status setup_globals(void)
{
    void* m_ptr = dlsym(RTLD_NEXT, "malloc");
    void* f_ptr = dlsym(RTLD_NEXT, "free");
    void* c_ptr = dlsym(RTLD_NEXT, "calloc");
    if (!m_ptr || !f_ptr || !c_ptr)
    {
        fprintf(stderr, "Error finding malloc or free or calloc function ptrs.\n");
        return FAILURE;
    }

    real_malloc = (real_malloc_t) m_ptr;
    real_free = (real_free_t) f_ptr;
    real_calloc = (real_calloc_t) c_ptr;
#ifdef DEBUG
    printf("Real malloc address %p.\n", m_ptr);
    printf("Real free address %p.\n", f_ptr);
    printf("Real calloc address %p.\n", c_ptr);
#endif
    return SUCCESS;
}

void* malloc(size_t bytes)
{
#ifdef DEBUG
    printf("Intercepted malloc!\n");
#endif
    tracker.allocs++;
    PRINT_STACK();
    void* result = real_malloc(bytes);
    track_allocation(result, MALLOC);
    return result;
}

void free(void* mem)
{
#ifdef DEBUG
    printf("Intercepted free!\n");
#endif
    tracker.frees++;
    PRINT_STACK();
    untrack_allocation(mem);
    real_free(mem);
}

void* calloc(size_t count, size_t bytes)
{
#ifdef DEBUG
    printf("Intercepted calloc!\n");
#endif
    tracker.allocs++;
    PRINT_STACK();
    void* result = real_calloc(count, bytes);
    track_allocation(result, CALLOC);
    return result;
}

void generate_alloc_summary(void)
{
    printf("Total allocations -- [%zu]\n", tracker.allocs);
    printf("Total frees -- [%zu]\n", tracker.frees);
    if (tracker.allocs != tracker.frees)
    {
        fprintf(stderr,
                "\033[0;31mFound discrepancy in allocations and frees!!!"
                " Difference is [%zu]\033[0m\n",
                tracker.allocs - tracker.frees);
        int size = hmlen(tracker.map);
        for (int i = 0; i < size; i++)
        {
            allocMap* entry = &tracker.map[i];
            fprintf(stderr,
                    "Leaked memory with address=[%p], allocated at=[%s] from a [%s] method.\n",
                    entry->key,
                    entry->value.allocatingMethod,
                    allocTypeStr[entry->value.type]);
        }
    }
}
