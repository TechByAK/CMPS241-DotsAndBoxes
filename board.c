#include "board.h"
#include <stdio.h>

void board_print(const Board *board)
{
    printf("\n     ");
    for (int col = 0; col <= COLS; col++)
        printf("%d   ", col + 1);
    putchar('\n');

    for (int row = 0; row <= ROWS; row++) {
        printf(" %d   +", row + 1);
        for (int col = 0; col < COLS; col++)
            printf("%s+", board->horizontal[row][col] ? "---" : "   ");
        putchar('\n');

        if (row == ROWS)
            break;

        printf("     ");
        for (int col = 0; col < COLS; col++)
            printf("%c %c ", board->vertical[row][col] ? '|' : ' ',
                   board->owner[row][col] ? board->owner[row][col] : ' ');
        puts(board->vertical[row][COLS] ? "|" : " ");
    }
}

static int claim_box(Board *board, int row, int col, char player)
{
    if (row < 0 || row >= ROWS || col < 0 || col >= COLS)
        return 0;

    if (board->owner[row][col] || !board->horizontal[row][col] ||
        !board->horizontal[row + 1][col] || !board->vertical[row][col] ||
        !board->vertical[row][col + 1])
        return 0;

    board->owner[row][col] = player;
    return 1;
}

int board_play(Board *board, char direction, int row, int col, char player)
{
    if (row < 1 || col < 1)
        return -1;
    row--;
    col--;

    if (direction == 'h' && row <= ROWS && col < COLS) {
        if (board->horizontal[row][col])
            return -1;
        board->horizontal[row][col] = true;

        int above = claim_box(board, row - 1, col, player);
        return above + claim_box(board, row, col, player);
    }

    if (direction == 'v' && row < ROWS && col <= COLS) {
        if (board->vertical[row][col])
            return -1;
        board->vertical[row][col] = true;

        int left = claim_box(board, row, col - 1, player);
        return left + claim_box(board, row, col, player);
    }

    return -1;
}
