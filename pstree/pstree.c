#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <assert.h>
#include <strings.h>
#include <testkit.h>
#include <getopt.h>
#include <sys/stat.h>
#include <dirent.h>
#include <sys/types.h>
#include <ctype.h>
#include <unistd.h>
#include "pstree.h"

/*
    -p 或 --show-pids: 打印每个进程的进程号。
    -n 或 --numeric-sort: 按照 pid 的数值从小到大顺序输出一个进程的直接孩子。
    -V 或 --version: 打印版本信息。
*/

static struct option long_options[] = {
    {"show-pids", no_argument, NULL, SHOW_PIDS},
    {"numeric-sort", no_argument, NULL, NUMERIC_SORT},
    {"version", no_argument, NULL, VERSION},
    {0, 0, 0, -1}
};

int procc;
ProcInfo procv[MAX_PROC_NUM];
List proct[MAX_PROC_NUM];
static bool show_pids = false, numeric_sort = false;

void print_usage() {
    printf("Usage:\n");
    printf("  pstree [-p|--show-pids]\n");
    printf("  pstree [-n|--numeric-sort]\n");
    printf("  pstree [-V|--version]\n");
}

void print_version() {
    printf("pstree\n");
    printf("v1.0\n");
}

int get_proc_info() {
    DIR *procDir = opendir("/proc");
    if (procDir == NULL) {
        perror("opendir");
        return -1;
    }

    char *path = (char *)malloc(512);
    struct dirent *entry;
    while ((entry = readdir(procDir)) != NULL) {
        if (entry->d_type == DT_DIR && isdigit(entry->d_name[0])) {
            sprintf(path, "/proc/%s/stat", entry->d_name);
            FILE *status = fopen(path, "r");
            if (status == NULL) {
                perror("fopen");
                closedir(procDir);
                return -1;
            }

            procc++;
            char c;
            char buf[100];
            int cnt = 0, dep = 0, len = 0;
            while (fscanf(status, "%c", &c)) {
                if (c == '(' && dep == 0) {
                    dep++;
                    continue;
                }
                if (c == ')' && dep == 1) {
                    dep--;
                    continue;
                }
                if (c == ' ' && dep == 0) {
                    switch (cnt) {
                        case 0:
                            sscanf(buf, "%d", &procv[procc].pid);
                            break;
                        case 1:
                            memcpy(procv[procc].name, buf, len);
                            break;
                        case 2:
                            procv[procc].state = buf[0];
                            break;
                        case 3:
                            sscanf(buf, "%d", &procv[procc].ppid);
                            break;
                    }
                    if (cnt == 3) {
                        break;
                    }
                    len = 0;
                    cnt++;
                    continue;
                }
                buf[len++] = c;
            }

            fclose(status);
        }
    }
    free(path);

    closedir(procDir);
    return 0;
}

void linkp(int x, int y) {
    List *temp = (List *)malloc(sizeof(List));
    temp->next = proct[y].next;
    temp->proc = &procv[x];
    proct[y].next = temp;
}

void build_proc_tree() {
    for (int i = 1; i <= procc; i++) {
        proct[i].proc = NULL;
    }

    for (int i = procc; i >= 1; i--) {
        if (procv[i].ppid == 0) {
            linkp(i, 0);
            continue;
        }
        for (int j = 1; j <= procc; j++) {
            if (procv[i].ppid == procv[j].pid) {
                linkp(i, j);
                break;
            }
        }
    }
}

void dfs_pstree(pid_t u, spchar *stack, int top, int rank, int depth) {
    int index = 0;
    for (int i = 1; i <= procc; i++) {
        if (procv[i].pid == u) {
            index = i;
            break;
        }
    }

    if (rank != 1 && rank != 0) {
        for (int i = 1; i <= top; i++) {
            if (stack[i] == VOID) {
                printf(" ");
            } else {
                printf("│");
            }
        }
    }

    if (depth != 0) {
        if (rank == 1) {
            printf("─┬─");
        } else if (rank == -1) {
            printf(" └─");
        } else if (rank == 0) {
            printf("───");
        } else {
            printf(" ├─");
        }
    }

    printf("%s", procv[index].name);
    if (show_pids == true) {
        printf("(%d)", procv[index].pid);
    }

    int len = strlen(procv[index].name);
    if (show_pids == true) {
        int x = procv[index].pid;
        while (x) {
            x /= 10;
            len++;
        }
        len += 2;
    }

    if (depth > 1) {
        stack[++top] = VOID;
        if (rank >= 1) {
            stack[++top] = LINE;
        } else {
            stack[++top] = VOID;
        }
        stack[++top] = VOID;
    }
    for (int i = 1; i <= len; i++) {
        stack[++top] = VOID;
    }

    int cntChild = 0;
    List *it = proct[index].next;
    while (it != NULL) {
        cntChild++;
        it = it->next;
    }

    if (numeric_sort == true) {
        pid_t preChild = 0;
        int vrank = 0;
        while (proct[index].next != NULL) {
            pid_t minChild = 0x7fffffff;
            List *it = proct[index].next;
            List *p = NULL;
            while (it != NULL) {
                if (it->proc->pid > preChild && it->proc->pid < minChild) {
                    minChild = it->proc->pid;
                    p = it;
                }
                it = it->next;
            }
            if (p != NULL) {
                preChild = p->proc->pid;
                vrank++;
                if (vrank == cntChild) {
                    if (vrank == 1) {
                        vrank = 0;
                    } else {
                        vrank = -1;
                    }
                }
                dfs_pstree(p->proc->pid, stack, top, vrank, depth + 2);
            } else {
                break;
            }
        }
    } else {
        List *it = proct[index].next;
        int vrank = 0;
        while (it != NULL) {
            vrank++;
            if (vrank == cntChild) {
                if (vrank == 1) {
                    vrank = 0;
                } else {
                    vrank = -1;
                }
            }
            dfs_pstree(it->proc->pid, stack, top, vrank, depth + 2);
            it = it->next;
        }
    }

    if (cntChild == 0) {
        printf("\n");
    }
}

void pstree() {
    spchar *stack = (spchar *)malloc(1024 * sizeof(spchar));
    List *p = proct[0].next;
    int rank = 0;
    while (p != NULL) {
        rank++;
        memset(stack, 0, 1024);
        dfs_pstree(p->proc->pid, stack, 0, (p->next == NULL) ? -1 : rank, 0);
        p = p->next;
    }
}

int main(int argc, char **argv) {
    int cmd = 0;
    int opt, option_index = 0;

    #define add(NAME) cmd |= (1 << NAME)
    #define check(NAME) (cmd & (1 << NAME))
    #define filt(NAME) (cmd ^ (1 << NAME))

    while ((opt = getopt_long(argc, argv, "pnV", long_options, &option_index)) != -1) {
        switch (opt) {
            case 'p':
            case SHOW_PIDS:
                add(SHOW_PIDS);
                show_pids = true;
                break;
            case 'n':
            case NUMERIC_SORT:
                add(NUMERIC_SORT);
                numeric_sort = true;
                break;
            case 'V':
            case VERSION:
                add(VERSION);
                break;
            default:
                print_usage();
                return 1;
        }
    }

    if (check(VERSION)) {
        if (filt(VERSION) != 0) {
            print_usage();
            return 1;
        }
        print_version();
        return 0;
    }

    get_proc_info();
    build_proc_tree();
    pstree();

    return 0;
}
