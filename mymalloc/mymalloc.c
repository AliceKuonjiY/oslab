#include <mymalloc.h>
#include <sys/syscall.h>

struct List {
    size_t length;
    struct List *prev;
    struct List *next;
};

typedef struct List List;

#define PAGE_SIZE       4096
#define CLASS_NUM       (sizeof(size_classes) / sizeof(uint32_t))
#define THREAD_NUM      10

#define list_to_ptr(list)   ((void *)list + sizeof_list)
#define ptr_to_list(ptr)    (List *)((void *)ptr - sizeof_list)
#define align_to_x(size, x) ((size / x + 1) * x)

typedef int pid_t;

const uint32_t size_classes[] = {
    8, 16, 32, 64, 128, 256, 512, 1024, 2048, 4096,
    8192, 16384, 32768, 65536, 131072, 262144, 524288,
    1048576, 2097152, 4194304, 8388608
};

const size_t sizeof_list = align_to_x(sizeof(List), 8);

uint8_t is_init[THREAD_NUM];
List *free_mem[THREAD_NUM][CLASS_NUM];

static int calc_class(size_t size) {
    for (int i = 0; i < CLASS_NUM; i++) {
        if (size <= size_classes[i]) {
            return i;
        }
    }
    return CLASS_NUM - 1;
}

static inline pid_t gettid(void) {
    pid_t tid;
    __asm__ volatile (
        "syscall"
        : "=a" (tid)
        : "0" (SYS_gettid)
        : "rcx", "r11", "memory"
    );
    return tid % THREAD_NUM;
}

static void init_list(int tid) {
    for (int i = 0; i < CLASS_NUM; i++) {
        free_mem[tid][i] = (List *)vmalloc(NULL, PAGE_SIZE * (i + 1) * 10000);
        if (free_mem[tid][i] == NULL) {
            continue;
        }
        free_mem[tid][i]->prev = free_mem[tid][i]->next = NULL;
        free_mem[tid][i]->length = PAGE_SIZE * (i + 1) * 10000 - sizeof_list;
    }
}

static inline void delete_list(List **head, List *node) {
    if (node->prev != NULL) {
        node->prev->next = node->next;
    } else {
        *head = node->next;
    }
    if (node->next != NULL) {
        node->next->prev = node->prev;
    }
}

static void free_list_mem(int tid, void *ptr) {
    List *node = ptr_to_list(ptr);
    int class = calc_class(node->length);

    node->next = free_mem[tid][class];
    node->prev = NULL;
    if (free_mem[tid][class] != NULL) {
        free_mem[tid][class]->prev = node;
    }
    free_mem[tid][class] = node;
}

static void *alloc_from_free(int tid, size_t size) {
    int class = calc_class(size);
    size = size_classes[class];

    List *now = free_mem[tid][class];
    if (now == NULL) {
        return NULL;
    } else if (now->length >= size) {
        List *new_node = NULL;
        if (now->length > 2 * (size + sizeof_list)) {
            new_node = (List *)(list_to_ptr(now) + now->length - size - sizeof_list);
            now->length -= size + sizeof_list;
            new_node->length = size;
            new_node->prev = new_node->next = NULL;
        } else {
            delete_list(&free_mem[tid][class], now);
            new_node = now;
        }
        new_node->prev = new_node->next = NULL;
        void *ptr = list_to_ptr(new_node);
        return ptr;
    } else {
        return NULL;
    }
}

static inline void *new_page_mem(int tid, size_t size) {
    List *new_node = (List *)vmalloc(NULL, size);
    if (new_node == NULL) {
        return NULL;
    } else {
        new_node->length = size - sizeof_list;
        new_node->prev = new_node->next = NULL;
        return list_to_ptr(new_node);
    }
}

void *mymalloc(size_t size) {
    void *ptr = NULL;
    size = align_to_x(size, 8);
    int tid = gettid();

    if (is_init[tid] == 0) {
        init_list(tid);
        is_init[tid] = 1;
    }
    ptr = alloc_from_free(tid, size);

    if (ptr == NULL) {
        ptr = new_page_mem(tid, align_to_x(size, PAGE_SIZE));
    }

    return ptr;
}

void myfree(void *ptr) {
    return;
    int tid = gettid();
    free_list_mem(tid, ptr);
}
