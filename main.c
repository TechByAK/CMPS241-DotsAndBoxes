#include "game.h"
#include <stdio.h>
#include <string.h>

static int menu(void)
{
    char line[128];
    for (;;) {
        puts("\nDots and Boxes");
        puts("1. Local two-player");
        puts("2. Play the hard bot");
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
            case 'q':
            case 'Q': return 0;
            }
        }
        puts("Choose one of the options shown.");
    }
}

int main(int argc, char **argv)
{
    if (argc == 1)
        return menu();
    if (argc == 2 && strcmp(argv[1], "--local") == 0)
        return game_run(LOCAL_GAME, -1, 0);
    if (argc == 2 && strcmp(argv[1], "--bot") == 0)
        return game_run(BOT_GAME, -1, 0);
    fprintf(stderr, "Usage: %s [--local | --bot]\n", argv[0]);
    return 2;
}
