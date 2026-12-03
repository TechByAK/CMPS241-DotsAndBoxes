#include "net.h"
#include <errno.h>
#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

static bool send_all(int fd, const unsigned char *bytes, size_t length)
{
    while (length > 0) {
        ssize_t sent = send(fd, bytes, length, 0);
        if (sent < 0 && errno == EINTR)
            continue;
        if (sent <= 0)
            return false;
        bytes += sent;
        length -= (size_t)sent;
    }
    return true;
}

static NetResult receive_all(int fd, unsigned char *bytes, size_t length)
{
    size_t received = 0;
    while (received < length) {
        ssize_t count = recv(fd, bytes + received, length - received, 0);
        if (count < 0 && errno == EINTR)
            continue;
        if (count < 0)
            return NET_ERROR;
        if (count == 0)
            return received == 0 ? NET_CLOSED : NET_ERROR;
        received += (size_t)count;
    }
    return NET_MOVE;
}

static int handshake(int fd)
{
    // Both sides write a short version banner before reading the peer's.
    const unsigned char version[] = { 'D', 'B', 'X', 1 };
    unsigned char peer[sizeof version];
    if (!send_all(fd, version, sizeof version) ||
        receive_all(fd, peer, sizeof peer) != NET_MOVE ||
        memcmp(version, peer, sizeof version) != 0) {
        fputs("Could not establish a compatible Dots and Boxes session.\n", stderr);
        close(fd);
        return -1;
    }
    return fd;
}

bool net_valid_port(const char *port)
{
    if (*port == '\0' || port[strspn(port, "0123456789")] != '\0')
        return false;
    unsigned long number = strtoul(port, NULL, 10);
    return number >= 1 && number <= 65535;
}

int net_host(const char *port)
{
    struct addrinfo hints = {
        .ai_family = AF_INET,
        .ai_socktype = SOCK_STREAM,
        .ai_flags = AI_PASSIVE | AI_NUMERICSERV
    };
    struct addrinfo *address;
    int result = getaddrinfo(NULL, port, &hints, &address);
    if (result != 0) {
        fprintf(stderr, "Could not resolve listening address: %s\n", gai_strerror(result));
        return -1;
    }

    int listener = socket(address->ai_family, address->ai_socktype, address->ai_protocol);
    if (listener < 0) {
        perror("socket");
        freeaddrinfo(address);
        return -1;
    }

    int reuse = 1;
    setsockopt(listener, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof reuse);
    result = bind(listener, address->ai_addr, address->ai_addrlen);
    freeaddrinfo(address);
    if (result < 0 || listen(listener, 1) < 0) {
        perror(result < 0 ? "bind" : "listen");
        close(listener);
        return -1;
    }

    printf("Hosting on TCP port %s. Waiting for Player B…\n", port);
    fflush(stdout);
    int peer;
    do {
        peer = accept(listener, NULL, NULL);
    } while (peer < 0 && errno == EINTR);
    if (peer < 0)
        perror("accept");
    close(listener);
    if (peer < 0)
        return -1;
    return handshake(peer);
}

int net_join(const char *host, const char *port)
{
    struct addrinfo hints = {
        .ai_family = AF_INET,
        .ai_socktype = SOCK_STREAM,
        .ai_flags = AI_NUMERICSERV
    };
    struct addrinfo *addresses;
    int result = getaddrinfo(host, port, &hints, &addresses);
    if (result != 0) {
        fprintf(stderr, "Could not resolve %s: %s\n", host, gai_strerror(result));
        return -1;
    }

    int fd = -1;
    int failure = ECONNREFUSED;
    for (struct addrinfo *address = addresses; address; address = address->ai_next) {
        fd = socket(address->ai_family, address->ai_socktype, address->ai_protocol);
        if (fd < 0) {
            failure = errno;
            continue;
        }
        if (connect(fd, address->ai_addr, address->ai_addrlen) == 0)
            break;
        failure = errno;
        close(fd);
        fd = -1;
    }
    freeaddrinfo(addresses);
    if (fd < 0) {
        fprintf(stderr, "Could not connect to %s:%s: %s\n", host, port, strerror(failure));
        return -1;
    }
    return handshake(fd);
}

bool net_send_move(int socket_fd, Move move)
{
    const unsigned char frame[] = {
        (unsigned char)move.direction,
        (unsigned char)move.row,
        (unsigned char)move.col
    };
    return send_all(socket_fd, frame, sizeof frame);
}

NetResult net_read_move(int socket_fd, Move *move)
{
    unsigned char frame[3];
    NetResult status = receive_all(socket_fd, frame, sizeof frame);
    if (status == NET_MOVE)
        *move = (Move){ (char)frame[0], frame[1], frame[2] };
    return status;
}
