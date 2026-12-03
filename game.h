#ifndef GAME_H
#define GAME_H

#include "board.h"

typedef enum { LOCAL_GAME, BOT_GAME, NETWORK_GAME } GameMode;

int game_run(GameMode mode, int socket_fd, int local_player);

#endif
