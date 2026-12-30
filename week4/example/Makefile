CC = gcc
CFLAGS = -Wall -Wextra -g

all: server client

%: %.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f server client

.PHONY: all clean
