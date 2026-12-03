CFLAGS ?= -std=c17 -Wall -Wextra -Wpedantic -g -O2
CPPFLAGS += -D_POSIX_C_SOURCE=200809L
THREAD_FLAGS = -pthread
OBJECTS = main.o game.o board.o bot.o net.o

dots-and-boxes: $(OBJECTS)
	$(CC) $(LDFLAGS) $(THREAD_FLAGS) -o $@ $(OBJECTS) $(LDLIBS)

%.o: %.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(THREAD_FLAGS) -c -o $@ $<

main.o: main.c game.h board.h net.h
game.o: game.c game.h board.h bot.h net.h
board.o: board.c board.h
bot.o: bot.c bot.h board.h
net.o: net.c net.h board.h

.PHONY: clean
clean:
	rm -f dots-and-boxes $(OBJECTS)
