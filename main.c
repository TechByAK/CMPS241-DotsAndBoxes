#include "game.h"
#include "net.h"
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static int network_game(const char *host, const char *port)
{
    if (!net_valid_port(port)) {
        fputs("Enter a TCP port between 1 and 65535.\n", stderr);
        return 2;
    }

    // A peer may close the connection immediately before a send.
    signal(SIGPIPE, SIG_IGN);
    int peer = host ? net_join(host, port) : net_host(port);
    if (peer < 0)
        return 1;

    int result = game_run(NETWORK_GAME, peer, host ? 1 : 0);
    close(peer);
    return result;
}

static int menu(void)
{
    char line[128];
    for (;;) {
        puts("\nDots and Boxes");
        puts("1. Local two-player");
        puts("2. Play the hard bot");
        puts("3. Host a LAN game (port " DEFAULT_PORT ")");
        puts("4. Join a LAN game");
        puts("q. Quit");
        fputs("> ", stdout);
        fflush(stdout);
        if (!fgets(line, sizeof line, stdin))
            return ferror(stdin) ? 1 : 0;

        char choice, extra;
        if (sscanf(line, " %c %c", &choice, &extra) == 1) {
            switch (choice) {
            case '1': return game_run(LOCAL_GAME, -1, 0);
            case '2': return game_run(BOT_GAME, -1, 0);
            case '3': return network_game(NULL, DEFAULT_PORT);
            case '4': {
                char host[128];
                fputs("Host IPv4 address or hostname > ", stdout);
                fflush(stdout);
                if (!fgets(line, sizeof line, stdin))
                    return ferror(stdin) ? 1 : 0;
                if (sscanf(line, " %127s %c", host, &extra) == 1)
                    return network_game(host, DEFAULT_PORT);
                puts("Enter one IPv4 address or hostname.");
                break;
            }
            case 'q':
            case 'Q': return 0;
            default: puts("Choose one of the options shown.");
            }
        } else {
            puts("Choose one of the options shown.");
        }
    }
}

int main(int argc, char **argv)
{
    // Keep the descriptor's state consistent with poll() during network play.
    setvbuf(stdin, NULL, _IONBF, 0);
    if (argc == 1)
        return menu();
    if (argc == 2 && strcmp(argv[1], "--local") == 0)
        return game_run(LOCAL_GAME, -1, 0);
    if (argc == 2 && strcmp(argv[1], "--bot") == 0)
        return game_run(BOT_GAME, -1, 0);
    if ((argc == 2 || argc == 3) && strcmp(argv[1], "--host") == 0)
        return network_game(NULL, argc == 3 ? argv[2] : DEFAULT_PORT);
    if ((argc == 3 || argc == 4) && strcmp(argv[1], "--join") == 0)
        return network_game(argv[2], argc == 4 ? argv[3] : DEFAULT_PORT);

    fprintf(stderr, "Usage: %s [--local | --bot | --host [PORT] | --join HOST [PORT]]\n",
            argv[0]);
    return 2;
}
