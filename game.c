#include "game.h"
#include "bot.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

typedef enum { BAD_INPUT, END_INPUT, VALID_MOVE, INPUT_ERROR } InputResult;

static InputResult read_move(Move *move)
{
    char line[128];
    if (!fgets(line, sizeof line, stdin))
        return ferror(stdin) ? INPUT_ERROR : END_INPUT;

    if (!strchr(line, '\n') && !feof(stdin)) {
        int next;
        do {
            next = getchar();
        } while (next != '\n' && next != EOF);
        puts("Input is too long. Try again.");
        return BAD_INPUT;
    }

    char direction, row, col, extra;
    int fields = sscanf(line, " %c %c %c %c", &direction, &row, &col, &extra);
    if (fields >= 1)
        direction = (char)tolower((unsigned char)direction);
    if (fields == 1 && direction == 'q')
        return END_INPUT;

    if (fields != 3 || row < '1' || row > '9' || col < '1' || col > '9') {
        puts("Enter a move like h 1 1.");
        return BAD_INPUT;
    }

    *move = (Move){ direction, row - '0', col - '0' };
    return VALID_MOVE;
}

static const char *player_name(GameMode mode, int turn)
{
    if (turn == 0)
        return "Player A";
    return mode == BOT_GAME ? "Hard bot (B)" : "Player B";
}

static void print_score(GameMode mode, const int scores[2])
{
    printf("%s: %d  %s: %d\n", player_name(mode, 0), scores[0],
           player_name(mode, 1), scores[1]);
}

int game_run(GameMode mode, int socket_fd, int local_player)
{
    (void)socket_fd;
    (void)local_player;
    Board board = {0};
    int scores[2] = {0};
    int turn = 0;

    puts("\nEnter h row col to draw right or v row col to draw down.");
    puts("Use the edge's starting dot. Example: h 1 1. Type q to quit.");
    board_print(&board);
    print_score(mode, scores);
    while (scores[0] + scores[1] < ROWS * COLS) {
        Move move;
        bool bot_turn = mode == BOT_GAME && turn == 1;
        if (bot_turn) {
            if (!bot_choose(&board, &move)) {
                fputs("The bot could not find a legal move.\n", stderr);
                return 1;
            }
        } else {
            printf("%s > ", player_name(mode, turn));
            fflush(stdout);
            InputResult input = read_move(&move);
            if (input == END_INPUT || input == INPUT_ERROR)
                return input == INPUT_ERROR;
            if (input == BAD_INPUT)
                continue;
        }

        int claimed = board_play(&board, move.direction, move.row, move.col,
                                 (char)('A' + turn));
        if (claimed < 0) {
            puts("That edge is outside the board or already drawn. Try again.");
            continue;
        }

        if (bot_turn)
            printf("Hard bot (B) played %c %d %d.\n", move.direction, move.row, move.col);
        scores[turn] += claimed;
        if (claimed == 0)
            turn = 1 - turn;
        board_print(&board);
        print_score(mode, scores);
    }

    printf("Final score | A: %d  B: %d\n", scores[0], scores[1]);
    if (scores[0] == scores[1])
        puts("Tie game!");
    else
        printf("%s wins!\n", player_name(mode, scores[0] > scores[1] ? 0 : 1));
    return 0;
}
