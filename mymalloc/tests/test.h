#ifndef TEST_H
#define TEST_H

#include <time.h>

#define MY_MALLOC mymalloc
#define MY_FREE myfree

void* MY_MALLOC(size_t size);
void MY_FREE(void* ptr);

#endif // TEST_H
