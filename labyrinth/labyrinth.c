#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <assert.h>
#include <testkit.h>
#include "labyrinth.h"

static int dr[4] = {-1, 1, 0, 0};
static int dc[4] = {0, 0, -1, 1};

static struct option long_options[] = {
    {"map", required_argument, NULL, MAP},
    {"player", required_argument, NULL, PLAYER},
    {"move", required_argument, NULL, MOVE},
    {"version", no_argument, NULL, VERSION},
    {0, 0, 0, -1}
};

void printUsage() {
    printf("Usage:\n");
    printf("  labyrinth --map map.txt --player id(0-9)\n");
    printf("  labyrinth -m map.txt -p id\n");
    printf("  labyrinth --map map.txt --player id(0-9) --move direction(up, down, left, right)\n");
    printf("  labyrinth --version\n");
}

bool isValidPlayer(char playerId) {
    return playerId >= '0' && playerId <= '9';
}

bool isEmptySpace(Labyrinth *labyrinth, int row, int col) {
    return labyrinth->map[row][col] == '.';
}

bool loadMap(Labyrinth *labyrinth, const char *filename) {
    FILE *file = fopen(filename, "r");
    if (file == NULL) {
        return false;
    }

    fseek(file, 0, SEEK_END);
    long file_size = ftell(file);
    fseek(file, 0, SEEK_SET);
    if (file_size > 10000) {
        return false;
    }

    for (int i = 0, r = 0, c = 0; i < file_size; i++) {
        char ch;
        if (fscanf(file, "%c", &ch) != 1) {
            fclose(file);
            return false;
        }
        if (ch == '\n') {
            labyrinth->cols = c;
            labyrinth->rows = r + 1;
            c = 0;
            r++;
            continue;
        }
        if (labyrinth->rows > MAX_ROWS || labyrinth->cols > MAX_COLS) {
            fclose(file);
            return false;
        }
        labyrinth->map[r][c] = ch;
        c++;
    }
    fclose(file);
    return true;
}

void printMap(Labyrinth *labyrinth) {
    for (int r = 0; r < labyrinth->rows; r++) {
        for (int c = 0; c < labyrinth->cols; c++) {
            printf("%c", labyrinth->map[r][c]);
        }
        printf("\n");
    }
}

Position findPlayer(Labyrinth *labyrinth, char playerId) {
    Position pos = {-1, -1};
    for (int r = 0; r < labyrinth->rows; r++) {
        for (int c = 0; c < labyrinth->cols; c++) {
            char ch = labyrinth->map[r][c];
            if (ch >= '0' && ch <= '9' && ch == playerId) {
                pos.row = r;
                pos.col = c;
                return pos;
            }
        }
    }
    return pos;
}

Position findFirstEmptySpace(Labyrinth *labyrinth) {
    Position pos = {-1, -1};
    for (int r = 0; r < labyrinth->rows; r++) {
        for (int c = 0; c < labyrinth->cols; c++) {
            if (labyrinth->map[r][c] == '.') {
                pos.row = r;
                pos.col = c;
                return pos;
            }
        }
    }
    return pos;
}

bool movePlayer(Labyrinth *labyrinth, char playerId, int direction) {
    Position pos = findPlayer(labyrinth, playerId);
    int pr = pos.row, pc = pos.col;

    int nr = pos.row + dr[direction];
    int nc = pos.col + dc[direction];

    if (nr >= 0 && nr < labyrinth->rows && nc >= 0 && nc < labyrinth->cols && labyrinth->map[nr][nc] == '.') {
        labyrinth->map[nr][nc] = labyrinth->map[pr][pc];
        labyrinth->map[pr][pc] = '.';
        return true;
    }

    return false;
}

bool saveMap(Labyrinth *labyrinth, const char *filename) {
    FILE *file = fopen(filename, "w");
    if (file == NULL) {
        return false;
    }

    for (int r = 0; r < labyrinth->rows; r++) {
        for (int c = 0; c < labyrinth->cols; c++) {
            fprintf(file, "%c", labyrinth->map[r][c]);
        }
        fprintf(file, "\n");
    }

    fseek(file, 0, SEEK_SET);
    fclose(file);
    return true;
}

// Check if all empty spaces are connected using DFS
void dfs(Labyrinth *labyrinth, int row, int col, bool *visited) {
    visited[row * MAX_COLS + col] = true;
    for (int i = 0; i < 4; i++) {
        int nr = row + dr[i], nc = col + dc[i];
        if (nr >= 0 && nr < labyrinth->rows && nc >= 0 && nc < labyrinth->cols) {
            if (labyrinth->map[nr][nc] != '#' && !visited[nr * MAX_COLS + nc]) {
                dfs(labyrinth, nr, nc, visited);
            }
        }
    }
}

bool isConnected(Labyrinth *labyrinth) {
    bool *visited = malloc(MAX_ROWS * MAX_COLS * sizeof(bool));
    memset(visited, 0, MAX_ROWS * MAX_COLS * sizeof(bool));
    bool flag = false;
    for (int r = 0; r < labyrinth->rows; r++) {
        for (int c = 0; c < labyrinth->cols; c++) {
            if (labyrinth->map[r][c] != '#') {
                dfs(labyrinth, r, c, visited);
                flag = true;
                break;
            }
        }
        if (flag) {
            break;
        }
    }

    for (int r = 0; r < labyrinth->rows; r++) {
        for (int c = 0; c < labyrinth->cols; c++) {
            if (labyrinth->map[r][c] != '#' && !visited[r * MAX_COLS + c]) {
                free(visited);
                return false;
            }
        }
    }
    free(visited);
    return true;
}

int main(int argc, char *argv[]) {
    int cmd = 0;
    char mapPath[100] = {0};
    int direction = -1;
    char playerId = 0;

    #define add(NAME) cmd |= (1 << NAME)
    #define check(NAME) (cmd & (1 << NAME))
    #define filt(NAME) (cmd ^ (1 << NAME))

    int opt, option_index = 0;
    while ((opt = getopt_long(argc, argv, "m:p:", long_options, &option_index)) != -1) {
        switch (opt) {
            case 'm':
            case MAP:
                add(MAP);
                strcpy(mapPath, optarg);
                break;
            case 'p':
            case PLAYER:
                add(PLAYER);
                int len = strlen(optarg);
                if (len > 1) {
                    printUsage();
                    return 1;
                }
                playerId = optarg[0];
                break;
            case MOVE:
                add(MOVE);
                if (strcmp(optarg, "up") == 0) {
                    direction = UP;
                } else if (strcmp(optarg, "down") == 0) {
                    direction = DOWN;
                } else if (strcmp(optarg, "left") == 0) {
                    direction = LEFT;
                } else if (strcmp(optarg, "right") == 0) {
                    direction = RIGHT;
                }
                break;
            case VERSION:
                add(VERSION);
                if (optind < argc) {
                    printUsage();
                    return 1;
                }
                break;
            default:
                printUsage();
                return 1;
        }
    }

    if (!cmd) {
        printUsage();
        return 1;
    }

    // version
    if (check(VERSION)) {
        if (filt(VERSION)) {
            printUsage();
            return 1;
        } else {
            printf("Labyrinth Game\n");
            printf("v1.0\n");
            return 0;
        }
    }

    if (check(MAP)) {
        Labyrinth *labyrinth = malloc(sizeof(Labyrinth));
        if (!loadMap(labyrinth, mapPath)) {
            printf("Load map failure.\n");
            free(labyrinth);
            return 1;
        }

        if (check(PLAYER)) {
            if (playerId < '0' || playerId > '9') {
                printf("Invalid player ID.\n");
                free(labyrinth);
                return 1;
            }
            Position pos = findPlayer(labyrinth, playerId);
            if (pos.row == -1) {
                Position emptySpace = findFirstEmptySpace(labyrinth);
                if (emptySpace.row == -1) {
                    printf("Can't find or create player.\n");
                    free(labyrinth);
                    return 1;
                }
                labyrinth->map[emptySpace.row][emptySpace.col] = playerId;
                pos = emptySpace;
            }
        } else {
            printf("Invalid player ID.\n");
            free(labyrinth);
            return 1;
        }

        if (check(MOVE)) {
            if (!check(PLAYER)) {
                printUsage();
                free(labyrinth);
                return 1;
            }
            if (!movePlayer(labyrinth, playerId, direction)) {
                printf("Move failure.\n");
                free(labyrinth);
                return 1;
            }
        } else {
            printMap(labyrinth);
        }

        assert(saveMap(labyrinth, mapPath));
        free(labyrinth);
    } else {
        printUsage();
        return 1;
    }

    return 0;
}
