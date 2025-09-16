#ifndef TEST_PTHREAD_H
#define TEST_PTHREAD_H

#define PTHREAD_NUM_THREADS 6          // 线程数量
#define PTHREAD_NUM_ITERATIONS 100000  // 每个线程的迭代次数
#define PTHREAD_MAX_BLOCK_SIZE (4096 * 10)    // 最大分配块大小
#define PTHREAD_NUM_PTRS 100           // 每个线程保持的指针数量

// 线程参数结构
typedef struct {
    int thread_id;
    unsigned int seed;
    long allocations;
    long frees;
    double elapsed;
} thread_arg_t;

void* thread_random_alloc(void* arg);

// 线程函数：固定大小分配测试
void* thread_fixed_alloc(void* arg);

// 多线程随机分配测试
void test_mt_random_allocation();

// 多线程固定大小分配测试
void test_mt_fixed_allocation();

// 多线程竞争测试：所有线程共享同一个指针数组
void test_mt_contention();

#endif // TEST_PTHREAD_H
