CC = gcc
CFLAGS = -Wall -Wextra -g

all: server client talk

%: %.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f server client talk

.PHONY: all clean
