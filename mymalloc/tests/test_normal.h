#ifndef TEST_NORMAL_H
#define TEST_NORMAL_H

// 测试参数配置
#define NORMAL_NUM_ITERATIONS 100000  // 每次测试的迭代次数
#define NORMAL_MAX_BLOCK_SIZE (4096 * 10)    // 最大分配块大小
#define NORMAL_NUM_PTRS 1000          // 同时保持的指针数量

// 性能测试1: 随机大小分配和释放
void test_random_allocation();

// 性能测试2: 固定大小分配和释放
void test_fixed_size_allocation();

// 性能测试3: 分配大量小块然后一次性释放
void test_bulk_allocation();

// 性能测试4: 分配释放交替模式
void test_interleaved_allocation();

#endif // TEST_NORMAL_H
