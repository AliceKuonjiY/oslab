#include <mymalloc.h>

#ifdef FREESTANDING

// This checks whether your code works for
// freestanding environments.

#define PAGE_NUM 512

static char static_mem[PAGE_SIZE * PAGE_NUM];
static int used_page[PAGE_NUM];

void *vmalloc(void *addr, size_t length) {
    if (addr != NULL) {
        return NULL;
    }

    int page_num = length / PAGE_SIZE;

    for (int i = 0, num = 0; i < PAGE_NUM; i++) {
        if (used_page[i] == 0) {
            num++;
        } else {
            num = 0;
        }
        if (num == page_num) {
            for (int j = i - num + 1; j <= i; j++) {
                used_page[j] = 1;
            }
            return &static_mem[PAGE_SIZE * (i - num + 1)];
        }
    }

    return NULL;
}

void vmfree(void *addr, size_t length) {
    int offset = (addr - (void *)static_mem) / PAGE_SIZE;
    int page_num = length / PAGE_SIZE;
    for (int i = 0; i < page_num; i++) {
        used_page[offset + i] = 0;
    }
}

#else

#include <sys/mman.h>

void *vmalloc(void *addr, size_t length) {
    // length must be aligned to page size (4096).
    void *result = mmap(addr, length, PROT_READ | PROT_WRITE,
                       MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (result == MAP_FAILED) {
        return NULL;
    }
    return result;
}

void vmfree(void *addr, size_t length) {
    munmap(addr, length);
}

#endif
