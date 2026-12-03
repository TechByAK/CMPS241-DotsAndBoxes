#ifndef NET_H
#define NET_H

#include "board.h"

#define DEFAULT_PORT "4242"

typedef enum { NET_MOVE, NET_CLOSED, NET_ERROR } NetResult;

bool net_valid_port(const char *port);
int net_host(const char *port);
int net_join(const char *host, const char *port);
bool net_send_move(int socket_fd, Move move);
NetResult net_read_move(int socket_fd, Move *move);

#endif
