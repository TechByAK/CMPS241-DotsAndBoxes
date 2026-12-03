#include "game.h"
#include "bot.h"
#include "net.h"
#include <errno.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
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

static int wait_for_local_input(int socket_fd)
{
    struct pollfd ready[] = {
        { .fd = STDIN_FILENO, .events = POLLIN },
        { .fd = socket_fd, .events = POLLIN }
    };
    int result;
    do {
        result = poll(ready, sizeof ready / sizeof ready[0], -1);
    } while (result < 0 && errno == EINTR);
    if (result < 0) {
        perror("poll");
        return -1;
    }
    if (ready[1].revents) {
        unsigned char byte;
        ssize_t received;
        do {
            received = recv(socket_fd, &byte, sizeof byte, MSG_PEEK);
        } while (received < 0 && errno == EINTR);
        if (received == 0) {
            puts("\nOpponent disconnected.");
            return 0;
        }
        if (received > 0)
            fputs("\nOpponent sent data out of turn.\n", stderr);
        else
            perror("recv");
        return -1;
    }
    return 1;
}

int game_run(GameMode mode, int socket_fd, int local_player)
{
    Board board = {0};
    int scores[2] = {0};
    int turn = 0;

    if (mode == NETWORK_GAME)
        printf("\nConnected. You are %s.\n", player_name(mode, local_player));
    puts("\nEnter h row col to draw right or v row col to draw down.");
    puts("Use the edge's starting dot. Example: h 1 1. Type q to quit.");
    board_print(&board);
    print_score(mode, scores);
    while (scores[0] + scores[1] < ROWS * COLS) {
        Move move;
        bool bot_turn = mode == BOT_GAME && turn == 1;
        bool remote_turn = mode == NETWORK_GAME && turn != local_player;
        if (remote_turn) {
            printf("Waiting for %s...\n", player_name(mode, turn));
            fflush(stdout);
            NetResult status = net_read_move(socket_fd, &move);
            if (status == NET_CLOSED) {
                puts("Opponent disconnected.");
                return 0;
            }
            if (status == NET_ERROR) {
                fputs("Could not read a complete move from the opponent.\n", stderr);
                return 1;
            }
        } else if (bot_turn) {
            if (!bot_choose(&board, &move)) {
                fputs("The bot could not find a legal move.\n", stderr);
                return 1;
            }
        } else {
            printf("%s > ", player_name(mode, turn));
            fflush(stdout);
            if (mode == NETWORK_GAME) {
                int ready = wait_for_local_input(socket_fd);
                if (ready <= 0)
                    return ready < 0;
            }
            InputResult input = read_move(&move);
            if (input == END_INPUT || input == INPUT_ERROR)
                return input == INPUT_ERROR;
            if (input == BAD_INPUT)
                continue;
        }

        int claimed = board_play(&board, move.direction, move.row, move.col,
                                 (char)('A' + turn));
        if (claimed < 0) {
            if (remote_turn || bot_turn) {
                fputs(remote_turn ? "Opponent sent an invalid move.\n" :
                      "The bot selected an invalid move.\n", stderr);
                return 1;
            }
            puts("That edge is outside the board or already drawn. Try again.");
            continue;
        }

        if (mode == NETWORK_GAME && !remote_turn && !net_send_move(socket_fd, move)) {
            fputs("Could not send the move to the opponent.\n", stderr);
            return 1;
        }
        if (remote_turn)
            printf("%s played %c %d %d.\n", player_name(mode, turn),
                   move.direction, move.row, move.col);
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
