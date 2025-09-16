#define BUFFER_SIZE 4096
#define MAX_PATH_LENGTH 1024
#define DEFAULT_PORT 8080
#define QUEUE_SIZE 128

typedef struct {
	char method[10];
	char URL[MAX_PATH_LENGTH];
	char query_string[MAX_PATH_LENGTH];
	char version[20];
    int state_code;
} Request;

typedef struct {
    int queue[QUEUE_SIZE];
    int head, tail;
} Queue;
