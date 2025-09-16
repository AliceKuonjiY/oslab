#ifndef SPERF_H
#define SPERF_H

#define MAX_SYSCALLS 1024
#define PRINT_FREQUENT 10
#define TOP_N 5

typedef struct {
    char name[64];
    int count;
    double time;
} syscall_stat;

typedef struct {
    syscall_stat stats[MAX_SYSCALLS];
    int count;
    double total_time;
} syscall_stats;

void print_usage();
int parse_strace_line(char *line, char *syscall_name, double *time);
void add_syscall(syscall_stats *stats, const char *name, double time);
void print_top_syscalls(syscall_stats *stats, int n);
int read_line(int fd, char *buf);
int regex_match(const char *pattern, char *text, char *str);
long long get_time();
void do_child(int fd, int argc, char **exec_argv);
void do_parent(int fd);

#endif
