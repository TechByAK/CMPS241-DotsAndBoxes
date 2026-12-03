#ifndef BOARD_H
#define BOARD_H

#include <stdbool.h>

enum { ROWS = 4, COLS = 5 };

typedef struct {
    char direction;
    int row;
    int col;
} Move;

typedef struct {
    bool horizontal[ROWS + 1][COLS];
    bool vertical[ROWS][COLS + 1];
    char owner[ROWS][COLS];
} Board;

void board_print(const Board *board);
int board_play(Board *board, char direction, int row, int col, char player);

#endif
