#include <testkit.h>
#include <string.h>
#include <stdlib.h>
#include <kvdb.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>
#include <stdio.h>
// #include <assert.h>

char key0[1000][150], value0[1000][150];

SystemTest(test_kvdb_random_puts_gets, ((const char *[]){})) {
    return;
    struct kvdb_t db;
    srand(time(0));

    for (int t = 1; t <= 10; t++) {
        tk_assert(kvdb_open(&db, "/tmp/test.db") == 0, "Must open db");

        for (int i = 0; i < 1000; i++) {
            int len1 = rand() % 118 + 10;
            int len2 = rand() % 118 + 10;
            for (int j = 0; j < len1; j++) {
                key0[i][j] = rand() % 26 + 'a';
            }
            key0[i][len1] = '\0';
            for (int j = 0; j < len2; j++) {
                value0[i][j] = rand() % 26 + 'a';
            }
            value0[i][len2] = '\0';
            tk_assert(kvdb_put(&db, key0[i], value0[i]) == 0, "Put success");
        }

        tk_assert(kvdb_close(&db) == 0, "Must close db");
        tk_assert(kvdb_open(&db, "/tmp/test.db") == 0, "Must open db");

        for (int i = 0; i < 1000; i++) {
            char get_value[128];
            tk_assert(kvdb_get(&db, key0[i], get_value, 128) == strlen(value0[i]), "Get success");
            printf("%d\n%s\n%s\n%s\n", i, key0[i], value0[i], get_value);
            tk_assert(strcmp(value0[i], get_value) == 0, "get value == value");
        }

        tk_assert(kvdb_close(&db) == 0, "Must close db");

        unlink("/tmp/test.db");
    }
}

void *thread_func(void *arg) {
    struct kvdb_t db;
    tk_assert(kvdb_open(&db, "/tmp/test.db") == 0, "Must open db");

    char key[100][150], value[100][150];

    for (int t = 1; t <= 10; t++) {
        for (int i = 0; i < 100; i++) {
            int len1 = rand() % 118 + 10;
            int len2 = rand() % 118 + 10;
            for (int j = 0; j < len1; j++) {
                key[i][j] = rand() % 26 + 'a';
            }
            key[i][len1] = '\0';
            for (int j = 0; j < len2; j++) {
                value[i][j] = rand() % 26 + 'a';
            }
            value[i][len2] = '\0';
            tk_assert(kvdb_put(&db, key[i], value[i]) == 0, "Put success");
        }

        tk_assert(kvdb_close(&db) == 0, "Must close db");
        tk_assert(kvdb_open(&db, "/tmp/test.db") == 0, "Must open db");

        for (int i = 0; i < 100; i++) {
            char get_value[128];
            int len = kvdb_get(&db, key[i], get_value, 128);
            // printf("%d %ld\n", len, strlen(value[i]));
            printf("%d\n%s\n%s\n%s\n", i, key[i], value[i], get_value);
            // fflush(stdout);
            tk_assert(len == strlen(value[i]), "Get success");
            tk_assert(strcmp(value[i], get_value) == 0, "get value == value");
        }
    }

    tk_assert(kvdb_close(&db) == 0, "Must close db");
    return NULL;
}

SystemTest(test_kvdb_thread_puts_gets, ((const char *[]){})) {
    srand(time(0));
    pthread_t tid[10];
    for (int i = 0; i < 10; i++) {
        pthread_create(&tid[i], NULL, thread_func, NULL);
    }
    for (int i = 0; i < 10; i++) {
        pthread_join(tid[i], NULL);
    }
    unlink("/tmp/test.db");
}

//void *thread_func(void *arg) {
//    struct kvdb_t db;
//    assert(kvdb_open(&db, "/tmp/test.db") == 0);
//
//    char key[100][150], value[100][150];
//
//    for (int t = 1; t <= 10; t++) {
//        for (int i = 0; i < 100; i++) {
//            int len1 = rand() % 118 + 10;
//            int len2 = rand() % 118 + 10;
//            for (int j = 0; j < len1; j++) {
//                key[i][j] = rand() % 26 + 'a';
//            }
//            key[i][len1] = '\0';
//            for (int j = 0; j < len2; j++) {
//                value[i][j] = rand() % 26 + 'a';
//            }
//            value[i][len2] = '\0';
//            assert(kvdb_put(&db, key[i], value[i]) == 0);
//        }
//
//        assert(kvdb_close(&db) == 0);
//        assert(kvdb_open(&db, "/tmp/test.db") == 0);
//
//        for (int i = 0; i < 100; i++) {
//            char get_value[128];
//            int len = kvdb_get(&db, key[i], get_value, 128);
//            assert(len == strlen(value[i]));
//            assert(strcmp(value[i], get_value) == 0);
//        }
//    }
//
//    assert(kvdb_close(&db) == 0);
//    return NULL;
//}

int main() {
    //srand(time(0));
    //pthread_t tid[10];
    //for (int i = 0; i < 10; i++) {
    //    pthread_create(&tid[i], NULL, thread_func, NULL);
    //}
    //for (int i = 0; i < 10; i++) {
    //    pthread_join(tid[i], NULL);
    //}
    //unlink("/tmp/test.db");
}
