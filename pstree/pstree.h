#ifndef PSTREE_H
#define PSTREE_H

#include <sys/types.h>

#define MAX_PROC_NUM 1024

enum {
    SHOW_PIDS,
    NUMERIC_SORT,
    VERSION
};

typedef enum {
    VOID,
    LINE,
} spchar;

typedef struct {
    pid_t pid, ppid;
    char name[256];
    char state;
} ProcInfo;

typedef struct List {
    struct List *next;
    ProcInfo *proc;
} List;

void print_usage();
void print_version();
int get_proc_info();
void linkp(int x, int y);
void dfs_pstree(pid_t u, spchar *stack, int top, int rank, int depth);
void build_proc_tree();
void pstree();

#endif
