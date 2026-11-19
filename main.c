#include "board.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

int main(void)
{
    Board board = {0};
    int scores[2] = {0};
    int turn = 0;
    char line[128];

    puts("Dots and Boxes");
    puts("Enter h row col to draw right or v row col to draw down.");
    puts("Use the edge's starting dot. Example: h 1 1. Type q to quit.");

    board_print(&board);
    while (scores[0] + scores[1] < ROWS * COLS) {
        char player = (char)('A' + turn);
        printf("A: %d  B: %d | Player %c > ", scores[0], scores[1], player);
        fflush(stdout);
        if (!fgets(line, sizeof line, stdin))
            return ferror(stdin) ? 1 : 0;

        if (!strchr(line, '\n') && !feof(stdin)) {
            int next;
            do {
                next = getchar();
            } while (next != '\n' && next != EOF);
            puts("Input is too long. Try again.");
            continue;
        }

        char direction, row, col, extra;
        int fields = sscanf(line, " %c %c %c %c", &direction, &row, &col, &extra);
        if (fields == 1 && tolower((unsigned char)direction) == 'q')
            return 0;

        if (fields != 3 || row < '1' || row > '9' || col < '1' || col > '9') {
            puts("Enter a move like h 1 1.");
            continue;
        }

        int claimed = board_play(&board, (char)tolower((unsigned char)direction),
                                 row - '0', col - '0', player);
        if (claimed < 0) {
            puts("That edge is outside the board or already drawn. Try again.");
            continue;
        }

        scores[turn] += claimed;
        if (claimed == 0)
            turn = 1 - turn;
        board_print(&board);
    }

    printf("Final score | A: %d  B: %d\n", scores[0], scores[1]);
    if (scores[0] == scores[1])
        puts("Tie game!");
    else
        printf("Player %c wins!\n", scores[0] > scores[1] ? 'A' : 'B');
    return 0;
}
