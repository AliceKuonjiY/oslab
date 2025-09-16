#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <time.h>
#include <stdbool.h>
#include <signal.h>

#include "httpd.h"

// Don't include these in another file.
#include "thread.h"
#include "thread-sync.h"

int port;
int server_socket;
struct sockaddr_in server_addr;
mutex_t respond_lock = MUTEX_INIT();
mutex_t accept_lock = MUTEX_INIT();
cond_t respond_cond = COND_INIT();
cond_t accept_cond = COND_INIT();
Queue resp_queue, recv_queue;

inline void enqueue(Queue *queue, int x) {
    queue->queue[queue->tail] = x;
    queue->tail = (queue->tail + 1) % QUEUE_SIZE;
}

inline int dequeue(Queue *queue) {
    int x = queue->queue[queue->head];
    queue->head = (queue->head + 1) % QUEUE_SIZE;
    return x;
}

inline bool try_dequeue(Queue *queue, int x) {
    int y = queue->queue[queue->head];
    if (y == x) {
        queue->head = (queue->head + 1) % QUEUE_SIZE;
        return true;
    } else {
        return false;
    }
}

inline bool is_empty(Queue *queue) {
    return queue->head == queue->tail;
}

void log_request(const char *method, const char *path, int status_code) {
    time_t now;
    struct tm *tm_info;
    char timestamp[26];

    time(&now);
    tm_info = localtime(&now);
    strftime(timestamp, 26, "%Y-%m-%d %H:%M:%S", tm_info);

    // In real systems, we write to a log file,
    // like /var/log/nginx/access.log
    printf("[%s] [%s] [/%s] [%d]\n", timestamp, method, path, status_code);
    fflush(stdout);
}

void do_child(int fd, Request *request) {
    static char request_method[128];
    static char query_string[MAX_PATH_LENGTH + 32];
    sprintf(request_method, "REQUEST_METHOD=%s", request->method);
    sprintf(query_string, "QUERY_STRING=%s", request->query_string);

    char *exec_argv = request->URL;
    char *exec_envp[] = {
        request_method,
        query_string,
        NULL
    };

    dup2(fd, stdout->_fileno); // dup stdout to pipe

    execve(exec_argv, &exec_argv, exec_envp);
}

Request *handle_request(int client_socket, char *respond) {
    char buffer[BUFFER_SIZE];
    int bytes_received;

    bytes_received = recv(client_socket, buffer, BUFFER_SIZE - 1, 0);
    if (bytes_received <= 0) {
        return NULL;
    }
    buffer[bytes_received] = '\0';

    Request *request = malloc(sizeof(Request));
    char *line_end = strstr(buffer, "\r\n");
    if (line_end) {
		*line_end = '\0';
        sscanf(buffer, "%s /%s %s", request->method, request->URL, request->version);
        for (int i = 0; i < strlen(request->URL); i++) {
            if (request->URL[i] == '?') {
                request->URL[i] = '\0';
                strcpy(request->query_string, &request->URL[i + 1]);
                break;
            }
        }
    }

    int fd = open(request->URL, O_RDONLY);
    if (fd < 0) {
        perror("File open failed");
        request->state_code = 404; // Not Found
        sprintf(respond, "%s 404 Not Found\r\n\r\n", request->version);
        return request;
    }

    // pipefd[0] is read end, pipefd[1] is write end
    int pipefd[2];
    if (pipe(pipefd) < 0) {
        perror("pipe");
        exit(EXIT_FAILURE);
    }

    pid_t child_pid = fork();
    if (child_pid < 0) {
        perror("fork");
        exit(EXIT_FAILURE);
    }

    if (child_pid == 0) {
        // child
        close(pipefd[0]);
        do_child(pipefd[1], request);
    } else {
        // parent
        close(pipefd[1]);
        int stat_loc;
        int pid = waitpid(child_pid, &stat_loc, 0);
        if (pid < 0) {
            perror("waitpid");
            exit(EXIT_FAILURE);
        } else if (WIFEXITED(stat_loc)) {
            int exit_status = WEXITSTATUS(stat_loc);
            if (exit_status == 0) {
                read(pipefd[0], respond, BUFFER_SIZE);
            } else {
                request->state_code = 500; // Internal Server Error
                sprintf(respond, "%s 500 Internal Server Error\r\n\r\n", request->version);
                return request;
            }
        } else {
            request->state_code = 500; // Internal Server Error
            sprintf(respond, "%s 500 Internal Server Error\r\n\r\n", request->version);
            return request;
        }
    }

    memcpy(buffer, respond, BUFFER_SIZE);
    line_end = strstr(buffer, " ");
    if (line_end) {
        char *code = line_end + 1;
        line_end = strstr(code, " ");
        if (line_end) {
            *line_end = '\0';
            request->state_code = atoi(code);
        }
    }

    return request;
}

void accept_thread(int tid) {
    int client_socket;
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);

    while (1) {
        client_socket = accept(server_socket, (struct sockaddr *)&client_addr, &client_len);
        if (client_socket < 0) {
            perror("Accept failed");
            continue;
        }

        struct timeval timeout;
        timeout.tv_sec = 30;
        timeout.tv_usec = 0;
        setsockopt(client_socket, SOL_SOCKET, SO_RCVTIMEO,
                   (const char*)&timeout, sizeof(timeout));
        setsockopt(client_socket, SOL_SOCKET, SO_SNDTIMEO,
                   (const char*)&timeout, sizeof(timeout));

        mutex_lock(&accept_lock);
        enqueue(&recv_queue, client_socket);
        cond_broadcast(&accept_cond);
        mutex_unlock(&accept_lock);
    }

    close(server_socket);
}

void server_thread(int tid) {
    while (1) {
        mutex_lock(&accept_lock);
        while (is_empty(&recv_queue)) {
            cond_wait(&accept_cond, &accept_lock);
        }
        int client_socket = dequeue(&recv_queue);
        mutex_lock(&respond_lock);
        enqueue(&resp_queue, client_socket);
        mutex_unlock(&respond_lock);
        mutex_unlock(&accept_lock);

        char respond[BUFFER_SIZE];
        Request *request = handle_request(client_socket, respond);
        send(client_socket, respond, strlen(respond), 0);
        close(client_socket);
        log_request(request->method, request->URL, request->state_code);

        mutex_lock(&respond_lock);
        while (is_empty(&resp_queue) || !try_dequeue(&resp_queue, client_socket)) {
            cond_wait(&respond_cond, &respond_lock);
        }
        cond_broadcast(&respond_cond);
        mutex_unlock(&respond_lock);

        free(request);
    }

    close(server_socket);
}

int main(int argc, char *argv[]) {
    port = (argc > 1) ? atoi(argv[1]) : DEFAULT_PORT;

    signal(SIGPIPE, SIG_IGN);

    if ((server_socket = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    int opt = 1;
    if (setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("Setsockopt failed");
        exit(EXIT_FAILURE);
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(port);

    if (bind(server_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Bind failed");
        exit(EXIT_FAILURE);
    }

    if (listen(server_socket, SOMAXCONN) < 0) {
        perror("Listen failed");
        exit(EXIT_FAILURE);
    }

    printf("Server listening on port %d...\n", port);

    spawn(accept_thread);
    spawn(server_thread);
    spawn(server_thread);
    spawn(server_thread);
    spawn(server_thread);

    join();

    return 0;
}
