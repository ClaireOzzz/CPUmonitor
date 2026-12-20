.PHONY: all clean

CC = gcc
CFLAGS = -Wall -Wextra -g -fsanitize=address

all: cpustat memstat
	
cpustat: cpustat.c
	$(CC) $(CFLAGS) $^ -o $@

memstat: sources/memstat.c
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f *.o cpustat memstat
