.PHONY: all clean

CC = gcc
CFLAGS = -Wall -Wextra -g -fsanitize=address

all: cpustat memstat loadstat pidstat
	
cpustat: cpustat.c
	$(CC) $(CFLAGS) $^ -o $@

memstat: sources/memstat.c
	$(CC) $(CFLAGS) $^ -o $@

loadstat: sources/loadstat.c
	$(CC) $(CFLAGS) $^ -o $@

pidstat: sources/pidstat.c
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f *.o cpustat memstat loadstat pidstat
