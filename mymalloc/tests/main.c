#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <assert.h>
#include <mymalloc.h>
#include "test_normal.h"
#include "test_pthread.h"

int main() {
    srand(time(NULL));  // 初始化随机数种子

    printf("开始内存分配性能测试...\n");
    printf("每次测试迭代次数: %d\n", NORMAL_NUM_ITERATIONS);
    printf("最大块大小: %d bytes\n", NORMAL_MAX_BLOCK_SIZE);
    printf("同时保持的指针数: %d\n\n", NORMAL_NUM_PTRS);

    test_random_allocation();
    test_fixed_size_allocation();
    test_bulk_allocation();
    test_interleaved_allocation();

    printf("开始多线程内存分配性能测试...\n");
    printf("线程数量: %d\n", PTHREAD_NUM_THREADS);
    printf("每个线程迭代次数: %d\n", PTHREAD_NUM_ITERATIONS);
    printf("最大块大小: %d bytes\n", PTHREAD_MAX_BLOCK_SIZE);
    printf("每个线程保持的指针数: %d\n\n", PTHREAD_NUM_PTRS);

    test_mt_random_allocation();
    test_mt_fixed_allocation();
    test_mt_contention();

    printf("\n所有多线程测试完成!\n");
 
    printf("\n所有测试完成!\n");
    return 0;
}
