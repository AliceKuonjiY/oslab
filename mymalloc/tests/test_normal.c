#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <assert.h>
#include "test.h"
#include "test_normal.h"

// 性能测试1: 随机大小分配和释放
void test_random_allocation() {
    printf("性能测试1: 随机大小分配和释放\n");
    clock_t start = clock();

    void* pointers[NORMAL_NUM_PTRS] = {0};
    size_t sizes[NORMAL_NUM_PTRS] = {0};

    for (int i = 0; i < NORMAL_NUM_ITERATIONS; i++) {
        int index = rand() % NORMAL_NUM_PTRS;

        // 随机决定是分配还是释放
        if (pointers[index] == NULL || rand() % 3 != 0) {
            // 释放现有块(如果有)
            if (pointers[index] != NULL) {
                MY_FREE(pointers[index]);
                pointers[index] = NULL;
            }

            // 分配新块
            sizes[index] = (rand() % NORMAL_MAX_BLOCK_SIZE) + 1;
            pointers[index] = MY_MALLOC(sizes[index]);

            // 验证分配是否成功
            assert(pointers[index] != NULL);
        } else {
            // 释放块
            MY_FREE(pointers[index]);
            pointers[index] = NULL;
        }
    }

    // 释放所有剩余块
    for (int i = 0; i < NORMAL_NUM_PTRS; i++) {
        if (pointers[i] != NULL) {
            MY_FREE(pointers[i]);
        }
    }

    clock_t end = clock();
    double elapsed = (double)(end - start) / CLOCKS_PER_SEC;
    printf("随机分配测试: %.4f 秒\n", elapsed);
}

// 性能测试2: 固定大小分配和释放
void test_fixed_size_allocation() {
    printf("性能测试2: 固定大小分配和释放\n");
    clock_t start = clock();

    void* pointers[NORMAL_NUM_PTRS] = {0};
    const size_t fixed_size = 64;  // 固定块大小

    for (int i = 0; i < NORMAL_NUM_ITERATIONS; i++) {
        int index = rand() % NORMAL_NUM_PTRS;

        if (pointers[index] == NULL) {
            // 分配新块
            pointers[index] = MY_MALLOC(fixed_size);
            assert(pointers[index] != NULL);
        } else {
            // 释放块
            MY_FREE(pointers[index]);
            pointers[index] = NULL;
        }
    }

    // 释放所有剩余块
    for (int i = 0; i < NORMAL_NUM_PTRS; i++) {
        if (pointers[i] != NULL) {
            MY_FREE(pointers[i]);
        }
    }

    clock_t end = clock();
    double elapsed = (double)(end - start) / CLOCKS_PER_SEC;
    printf("固定大小分配测试: %.4f 秒\n", elapsed);
}

// 性能测试3: 分配大量小块然后一次性释放
void test_bulk_allocation() {
    printf("性能测试3: 分配大量小块然后一次性释放\n");
    clock_t start = clock();

    void* pointers[NORMAL_NUM_PTRS] = {0};
    const size_t small_size = 16;  // 小块大小

    // 分配所有块
    for (int i = 0; i < NORMAL_NUM_PTRS; i++) {
        pointers[i] = MY_MALLOC(small_size);
        assert(pointers[i] != NULL);
    }

    // 一次性释放所有块
    for (int i = 0; i < NORMAL_NUM_PTRS; i++) {
        MY_FREE(pointers[i]);
    }

    clock_t end = clock();
    double elapsed = (double)(end - start) / CLOCKS_PER_SEC;
    printf("批量分配释放测试: %.4f 秒\n", elapsed);
}

// 性能测试4: 分配释放交替模式
void test_interleaved_allocation() {
    printf("性能测试4: 分配释放交替模式\n");
    clock_t start = clock();

    for (int i = 0; i < NORMAL_NUM_ITERATIONS; i++) {
        void* ptr1 = MY_MALLOC(64);
        void* ptr2 = MY_MALLOC(128);
        void* ptr3 = MY_MALLOC(256);

        assert(ptr1 != NULL && ptr2 != NULL && ptr3 != NULL);

        MY_FREE(ptr2);

        void* ptr4 = MY_MALLOC(512);
        assert(ptr4 != NULL);

        MY_FREE(ptr1);
        MY_FREE(ptr3);
        MY_FREE(ptr4);
    }

    clock_t end = clock();
    double elapsed = (double)(end - start) / CLOCKS_PER_SEC;
    printf("交错分配释放测试: %.4f 秒\n", elapsed);
}

