# Dots and Boxes

CMPS 241 systems programming project, Sprints 1–3. Sprint 1 base by Alex and Housni.

## Build and play

```sh
make
./dots-and-boxes
```

The menu offers local two-player, hard bot, host and join. Use `h row col` to draw right from a dot and `v row col` to draw down. Coordinates start at 1. A player who claims one or two boxes keeps the turn. Type `q` on your turn to quit.

```sh
./dots-and-boxes --local
./dots-and-boxes --bot
```

## Play on two machines

Use two machines that can reach one another over IPv4. Run `ip -4 addr` on the Linux host to find its address. The host plays A and moves first. The joining player plays B. The menu uses port 4242 and the CLI accepts a different port:

```sh
# Host
./dots-and-boxes --host 4242
# Join, using the host's actual IPv4 address
./dots-and-boxes --join 192.168.1.10 4242
```

Both machines validate and apply the same moves locally. Send only during your turn. This is a single-match LAN connection. The listener closes once the second player connects.

## Alpine VM startup

On the dedicated Alpine VM, use the maintenance console (Alt+F2) to sign in as root. Copy or clone the project into a writable folder. Install `build-base` with `apk add build-base` if needed, then run:

```sh
sh scripts/install-alpine-console.sh
reboot
```

The installer saves the existing inittab as `/etc/inittab.dots-and-boxes.bak` on the first change. The VM should boot straight into the game menu on tty1. After a game ends, press Enter to return to the menu. Other ttys keep their existing settings. To restore the prior startup configuration, copy the backup over `/etc/inittab` and reboot.

## Debug on Alpine

```sh
apk add build-base gdb valgrind
sh scripts/verify-alpine.sh
```

The script runs a full bot game under GDB and Valgrind, then tests one move per peer over a local TCP connection. It prints the log directory. For a demo, use the host and join commands on distinct machines and show the same board on both.

## Modules

- `board.c` stores the grid and validates and claims edges and boxes.
- `game.c` owns the scores, turn and console interaction for all game modes.
- `bot.c` evaluates legal moves using alpha-beta search and up to three search workers, including the main thread. A mutex protects assignment of root moves.
- `net.c` implements the IPv4 TCP connection, protocol version exchange and fixed-length move frames.
- `main.c` provides the menu and command-line entry points.

Repository: https://github.com/TechByAK/CMPS241-DotsAndBoxes
