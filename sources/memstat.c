#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef struct memstats {
	unsigned long long total;
	unsigned long long avail;
	unsigned long long used;
} memstats;


int main(void) {
	
	FILE* fileptr = fopen("/proc/meminfo", "r");
	if (!fileptr) {
		printf("Can't open meminfo at path\n");
		return 1;
	}

	char s[64]; // only 41 max needed, but we round up for safety
	char key[17]; //16 + 1 for \0
	unsigned long long val;
	memstats mstat = {0,0,0};

	while(fgets(s, sizeof(s), fileptr)) {
		int matched = sscanf(s, "%16[^:]: %llu kB", key, &val);
		//printf("matched: %d\n", matched);

		if (matched != 2) { 
			fclose(fileptr);
			return 1; 
		}

		if (!strcmp(key, "MemTotal")) { // assuming sscanf adds \0
			mstat.total = val;
		}
		if (!strcmp(key, "MemAvailable")) {
			mstat.avail = val;
		}
		if (mstat.avail != 0 && mstat.total != 0) {
			break;
		}
	}

	fclose(fileptr);

	if (mstat.total == 0 || mstat.avail == 0 || mstat.avail > mstat.total) {
	    printf("bad or missing info\n");
	    return 1;
	}

	//used = MemTotal − MemAvailable
	mstat.used = mstat.total - mstat.avail;
	
	printf("used: %llu kB, available: %llu kB, total: %llu kB\n", mstat.used, mstat.avail, mstat.total);
	double p = ((double)(mstat.used) / (double)(mstat.total)) * 100;
	printf("usedp : %.1f%%\n", p);

	return 0;
}
