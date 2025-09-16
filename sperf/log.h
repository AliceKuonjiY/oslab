#ifndef __LOG_H__
#define __LOG_H__

#define LOG_DEBUG "LOG_DEBUG"

enum log_level { DEBUG = 0, INFO, WARNING, ERROR, TRACE };

static enum log_level this_log_level = DEBUG;

static const char *log_level_str[] = { "DEBUG", "INFO", "WARNING", "ERROR", "TRACE" };

#ifdef LOG_DEBUG
    #define log_it(fmt, level_str, color, ...) \
        fprintf(stderr, "%s[%s:%u] %s\033[0m: " fmt "\n", color, __FILE__, __LINE__, level_str, ##__VA_ARGS__); \
        fflush(stderr);
#else
    #define log_it(fmt, level_str, color, ...) \
        while (0);
#endif

#define log(level, fmt, ...) \
    do { \
        if (!getenv(LOG_DEBUG)) \
            break; \
        if (level < this_log_level) \
            break; \
        const char *color = (level == DEBUG) ? "\033[36m" : \
                            (level == INFO) ? "\033[32m" : \
                            (level == WARNING) ? "\033[33m" : \
                            (level == ERROR) ? "\033[31m" : \
                            "\033[34m"; \
        log_it(fmt, log_level_str[level], color, ##__VA_ARGS__); \
    } while (0)
#endif
