#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include <errno.h>
#include <sys/types.h>
#include <dirent.h>

long checkPID(char* pidc) {
	char* endptr = pidc;
	errno = 0;
	long pidl = strtol( pidc, &endptr, 10); // base10
	// errno check, modifies on failure
	if (errno != 0) { goto pidfail; }
	// no numbers at all
	if (endptr == pidc) { goto pidfail; }
	// non-valid characters appeared
	if (*endptr != '\0') { goto pidfail; }
	// <= 0
	if (pidl <= 0) { goto pidfail; }
	// overflow underflow
	if (pidl > INT_MAX) { goto pidfail; }

	return pidl;

pidfail:
	char *s = strerror(errno);
	fprintf(stderr, "Invalid PID given due to: %s\n", s);
	return -1;
}

int main(int argc, char ** argv) {
	
	// 1. Get pid from argv
	if (argc < 2) { 
		fprintf(stderr, "missing pid argument\n");
		return 1;
	}
	
	// 2. Check it
	long pidl = checkPID(argv[1]);
	if (pidl < 0) { return 1; }

	// 3. Use it as a path, check how many subdirs there are = no. threads being used
	char* path = malloc(6 + strlen(argv[1]) + 5 + 1); // "/proc/<pid>/task"\0
	memcpy(path, "/proc/", 6);
	memcpy(path + 6, argv[1], strlen(argv[1]));
	memcpy(path + 6 + strlen(argv[1]), "/task", 6); // 6 includes \0
	
	DIR* dirp = opendir(path);
	if (!dirp) {
		char *s = strerror(errno);
		fprintf(stderr, "opendir(path) failed due to: %s\n", s);
		free(path);
		return 1;
	}

	int c = 0;
	while(readdir(dirp)) {
		c++;
	}

	printf("count: %d\n", c);
	closedir(dirp);
	free(path);
	return 0;
}
