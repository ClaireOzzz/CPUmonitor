.PHONY: all clean

CC = gcc
CFLAGS = -Wall -Wextra -g -fsanitize=address

all: cpustat
	
cpustat: cpustat.c
	$(CC) $(CFLAGS) $^ -o $@

clean:
	rm -f *.o cpustat
