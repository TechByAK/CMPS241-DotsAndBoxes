CFLAGS ?= -std=c17 -Wall -Wextra -Wpedantic -g

dots-and-boxes: main.o board.o
	$(CC) $(LDFLAGS) -o $@ main.o board.o $(LDLIBS)

main.o board.o: board.h

.PHONY: clean
clean:
	rm -f dots-and-boxes main.o board.o
