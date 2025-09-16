#ifndef LABYRINTH_H
#define LABYRINTH_H

#include <getopt.h>

#define MAX_ROWS 100
#define MAX_COLS 100
#define VERSION_INFO "Labyrinth Game"
#define BUFFER_SIZE 10000

typedef struct {
    char map[MAX_ROWS][MAX_COLS];
    int rows;
    int cols;
} Labyrinth;

typedef struct {
    int row;
    int col;
} Position;

enum {MAP, PLAYER, MOVE, VERSION};
enum {UP, DOWN, LEFT, RIGHT};

bool isValidPlayer(char playerId);
bool isEmptySpace(Labyrinth *labyrinth, int row, int col);
bool loadMap(Labyrinth *labyrinth, const char *filename);
Position findPlayer(Labyrinth *labyrinth, char playerId);
Position findFirstEmptySpace(Labyrinth *labyrinth);
bool movePlayer(Labyrinth *labyrinth, char playerId, int direction);
void printMap(Labyrinth *labyrinth);
bool saveMap(Labyrinth *labyrinth, const char *filename);
bool isConnected(Labyrinth *labyrinth);

#endif // LABYRINTH_H
