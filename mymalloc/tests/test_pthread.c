#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <assert.h>
#include <pthread.h>
#include "test.h"
#include "test_pthread.h"

void* thread_random_alloc(void* arg) {
    thread_arg_t* targ = (thread_arg_t*)arg;
    clock_t start = clock();

    void* pointers[PTHREAD_NUM_PTRS] = {0};
    size_t sizes[PTHREAD_NUM_PTRS] = {0};

    for (int i = 0; i < PTHREAD_NUM_ITERATIONS; i++) {
        int index = rand_r(&targ->seed) % PTHREAD_NUM_PTRS;

        if (pointers[index] == NULL || rand_r(&targ->seed) % 3 != 0) {
            // 释放现有块(如果有)
            if (pointers[index] != NULL) {
                MY_FREE(pointers[index]);
                targ->frees++;
                pointers[index] = NULL;
            }

            // 分配新块
            sizes[index] = (rand_r(&targ->seed) % PTHREAD_MAX_BLOCK_SIZE) + 1;
            pointers[index] = MY_MALLOC(sizes[index]);
            targ->allocations++;

            // 验证分配是否成功
            assert(pointers[index] != NULL);
        } else {
            // 释放块
            MY_FREE(pointers[index]);
            targ->frees++;
            pointers[index] = NULL;
        }
    }

    // 释放所有剩余块
    for (int i = 0; i < PTHREAD_NUM_PTRS; i++) {
        if (pointers[i] != NULL) {
            MY_FREE(pointers[i]);
            targ->frees++;
        }
    }

    clock_t end = clock();
    targ->elapsed = (double)(end - start) / CLOCKS_PER_SEC;
    return NULL;
}

// 线程函数：固定大小分配测试
void* thread_fixed_alloc(void* arg) {
    thread_arg_t* targ = (thread_arg_t*)arg;
    clock_t start = clock();

    void* pointers[PTHREAD_NUM_PTRS] = {0};
    const size_t fixed_size = 64;

    for (int i = 0; i < PTHREAD_NUM_ITERATIONS; i++) {
        int index = rand_r(&targ->seed) % PTHREAD_NUM_PTRS;

        if (pointers[index] == NULL) {
            // 分配新块
            pointers[index] = MY_MALLOC(fixed_size);
            targ->allocations++;
            assert(pointers[index] != NULL);
        } else {
            // 释放块
            MY_FREE(pointers[index]);
            targ->frees++;
            pointers[index] = NULL;
        }
    }

    // 释放所有剩余块
    for (int i = 0; i < PTHREAD_NUM_PTRS; i++) {
        if (pointers[i] != NULL) {
            MY_FREE(pointers[i]);
            targ->frees++;
        }
    }

    clock_t end = clock();
    targ->elapsed = (double)(end - start) / CLOCKS_PER_SEC;
    return NULL;
}

// 多线程随机分配测试
void test_mt_random_allocation() {
    pthread_t threads[PTHREAD_NUM_THREADS];
    thread_arg_t args[PTHREAD_NUM_THREADS];

    printf("\n多线程随机分配测试(%d线程)...\n", PTHREAD_NUM_THREADS);

    // 初始化线程参数
    for (int i = 0; i < PTHREAD_NUM_THREADS; i++) {
        args[i].thread_id = i;
        args[i].seed = time(NULL) + i;
        args[i].allocations = 0;
        args[i].frees = 0;
        args[i].elapsed = 0.0;
    }

    // 创建线程
    for (int i = 0; i < PTHREAD_NUM_THREADS; i++) {
        pthread_create(&threads[i], NULL, thread_random_alloc, &args[i]);
    }

    // 等待线程完成
    double total_time = 0.0;
    long total_allocs = 0;
    long total_frees = 0;

    for (int i = 0; i < PTHREAD_NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
        total_time += args[i].elapsed;
        total_allocs += args[i].allocations;
        total_frees += args[i].frees;
    }

    printf("总分配次数: %ld\n", total_allocs);
    printf("总释放次数: %ld\n", total_frees);
    printf("总时间: %.4f 秒\n", total_time);
    printf("平均吞吐量: %.2f 操作/秒\n", 
           (total_allocs + total_frees) / total_time);
}

// 多线程固定大小分配测试
void test_mt_fixed_allocation() {
    pthread_t threads[PTHREAD_NUM_THREADS];
    thread_arg_t args[PTHREAD_NUM_THREADS];

    printf("\n多线程固定大小分配测试(%d线程)...\n", PTHREAD_NUM_THREADS);

    // 初始化线程参数
    for (int i = 0; i < PTHREAD_NUM_THREADS; i++) {
        args[i].thread_id = i;
        args[i].seed = time(NULL) + i;
        args[i].allocations = 0;
        args[i].frees = 0;
        args[i].elapsed = 0.0;
    }

    // 创建线程
    for (int i = 0; i < PTHREAD_NUM_THREADS; i++) {
        pthread_create(&threads[i], NULL, thread_fixed_alloc, &args[i]);
    }

    // 等待线程完成
    double total_time = 0.0;
    long total_allocs = 0;
    long total_frees = 0;

    for (int i = 0; i < PTHREAD_NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
        total_time += args[i].elapsed;
        total_allocs += args[i].allocations;
        total_frees += args[i].frees;
    }

    printf("总分配次数: %ld\n", total_allocs);
    printf("总释放次数: %ld\n", total_frees);
    printf("总时间: %.4f 秒\n", total_time);
    printf("平均吞吐量: %.2f 操作/秒\n", 
           (total_allocs + total_frees) / total_time);
}

// 共享指针数组
static void *shared_pointers[PTHREAD_NUM_PTRS] = {0};
static size_t shared_sizes[PTHREAD_NUM_PTRS] = {0};
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

// 线程函数
static void *thread_func(void* arg) {
    thread_arg_t* targ = (thread_arg_t*)arg;
    clock_t start = clock();

    for (int i = 0; i < PTHREAD_NUM_ITERATIONS / PTHREAD_NUM_THREADS; i++) {
        int index = rand_r(&targ->seed) % PTHREAD_NUM_PTRS;

        pthread_mutex_lock(&mutex);
        if (shared_pointers[index] == NULL || rand_r(&targ->seed) % 3 != 0) {
            // 释放现有块(如果有)
            if (shared_pointers[index] != NULL) {
                MY_FREE(shared_pointers[index]);
                targ->frees++;
                shared_pointers[index] = NULL;
            }

            // 分配新块
            shared_sizes[index] = (rand_r(&targ->seed) % PTHREAD_MAX_BLOCK_SIZE) + 1;
            shared_pointers[index] = MY_MALLOC(shared_sizes[index]);
            targ->allocations++;

            assert(shared_pointers[index] != NULL);
        } else {
            // 释放块
            MY_FREE(shared_pointers[index]);
            targ->frees++;
            shared_pointers[index] = NULL;
        }
        pthread_mutex_unlock(&mutex);
    }

    targ->elapsed = (double)(clock() - start) / CLOCKS_PER_SEC;
    return NULL;
};

// 多线程竞争测试：所有线程共享同一个指针数组
void test_mt_contention() {
    pthread_t threads[PTHREAD_NUM_THREADS];
    thread_arg_t args[PTHREAD_NUM_THREADS];

    printf("\n多线程竞争测试(%d线程共享指针数组)...\n", PTHREAD_NUM_THREADS);

    // 初始化线程参数
    for (int i = 0; i < PTHREAD_NUM_THREADS; i++) {
        args[i].thread_id = i;
        args[i].seed = time(NULL) + i;
        args[i].allocations = 0;
        args[i].frees = 0;
        args[i].elapsed = 0.0;
    }

    // 创建线程
    for (int i = 0; i < PTHREAD_NUM_THREADS; i++) {
        pthread_create(&threads[i], NULL, thread_func, &args[i]);
    }

    // 等待线程完成
    double total_time = 0.0;
    long total_allocs = 0;
    long total_frees = 0;

    for (int i = 0; i < PTHREAD_NUM_THREADS; i++) {
        pthread_join(threads[i], NULL);
        total_time = (args[i].elapsed > total_time) ? args[i].elapsed : total_time;
        total_allocs += args[i].allocations;
        total_frees += args[i].frees;
    }

    // 释放剩余内存
    pthread_mutex_lock(&mutex);
    for (int i = 0; i < PTHREAD_NUM_PTRS; i++) {
        if (shared_pointers[i] != NULL) {
            MY_FREE(shared_pointers[i]);
            total_frees++;
        }
    }
    pthread_mutex_unlock(&mutex);
    pthread_mutex_destroy(&mutex);

    printf("总分配次数: %ld\n", total_allocs);
    printf("总释放次数: %ld\n", total_frees);
    printf("总时间: %.4f 秒\n", total_time);
    printf("平均吞吐量: %.2f 操作/秒\n", 
           (total_allocs + total_frees) / total_time);
}
