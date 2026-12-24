#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>
#include <errno.h>
#include <sys/types.h>
#include <dirent.h>
#include <stdbool.h>

typedef struct threadsample {
	unsigned long long tid;
	unsigned long long utime;
	unsigned long long stime;
} threadsample;

long checkName(char* pidc, bool errpr) {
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
	if (errpr) {
		fprintf(stderr, "Invalid PID or non-numerical PID\n");
	}
	return -1;
}

int gettidstat(char* p, char* tid) {
	// /proc/pid/task/tid/stat
	size_t pathlen = strlen(p) + 1 + strlen(tid) + 5 + 1;
	char* newp = malloc(pathlen);
	if (!newp) { return 1; }
	newp = memcpy(newp, p, strlen(p)); 
	memcpy(newp + strlen(p), "/", 1); // replace prev \0 with /
	memcpy(newp + strlen(p) + 1, tid, strlen(tid)); 
	memcpy(newp + strlen(p) + 1 + strlen(tid), "/stat", 6);//
	//printf("%s\n", newp);

	FILE* fileptr = fopen(newp, "r");
	if (!fileptr) {
		fprintf(stderr, "Can't fopen %s/%s/stat\n", p, tid);
		free(newp);
		return 1;
	}

	char s[512];
	char* sptr = fgets(s, sizeof(s), fileptr);
	if (!sptr) { goto fail; }
	
	// skip over 2nd entry (file name)
	sptr = strrchr(sptr, ')'); // last occurance
	if (!sptr) { goto fail; }

	// strchr to get to 14th and 15th field 
	for (int i = 0; i < 12; i++) {
		sptr = strchr(sptr, ' '); // first occurance
		if (!sptr) { goto fail; }
		sptr++;
	}

	unsigned long long utime;
	unsigned long long stime;
	int matched = sscanf(sptr, "%llu %llu", &utime, &stime);
	if (matched != 2) {
		fprintf(stderr, "sscanf failed\n");
		goto fail;
	}

	printf("tid: %s utime: %llu, stime: %llu\n", tid, utime, stime);
	free(newp);
	fclose(fileptr);
	return 0;

fail:
	fprintf(stderr, "Problem with %s/%s/stat\n", p, tid);
	free(newp);
	fclose(fileptr);
	return 1;
}

threadsample* getThreadSample(int* c, struct dirent* rddir, char* path) {
	while(rddir) {
		// check name
		long tid = checkName(rddir->d_name, false);
		if (tid >= 0) { 
			int failed = gettidstat(path, rddir->d_name);
			if (!failed) { c++; }
		}
		rddir = readdir(dirp);
	}
}

int main(int argc, char ** argv) {
	
	// 1. Get pid from argv
	if (argc < 2) { 
		fprintf(stderr, "missing pid argument\n");
		return 1;
	}
	
	// 2. Check it
	long pidl = checkName(argv[1], true);
	if (pidl < 0) { return 1; }

	// 3. Use it as a path, check how many subdirs there are = no. threads being used
	char* path = malloc(strlen(argv[1]) + 12); // "/proc/<pid>/task"\0
	if (!path) { return 1; }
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

	int c1 = 0, c2 = 0;
	struct dirent* rddir = readdir(dirp);
	threadsample* t1 = NULL, t2 = NULL;

	t1 = getThreadSample(&c1, rddir);

	while(1) {
		sleep(1);
		t2 = getThreadSample(&c2, rddir, path);
		
		t1 = t2;
		t2 = NULL;
	}
	
	printf("count: %d\n", c);
	closedir(dirp);
	free(path);
	return 0;
}
