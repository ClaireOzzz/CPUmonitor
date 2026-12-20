#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef struct loadstats {
	float lav1;
	float lav2;
	float lav3;
	int running;
	int total;
} loadstats;

int ncores; 

int main(void) {
	
	FILE* fileptr = fopen("/proc/loadavg", "r");
	if (!fileptr) {
		printf("Can't open loadavg at path\n");
		return 1;
	}

	char s[64]; // safe buf size
	loadstats lstat;

	char* sptr = fgets(s, sizeof(s), fileptr); // get 1 line only
	if (!sptr) {
		printf("fgets failed\n");
		fclose(fileptr);
		return 1;
	}

	int matched = sscanf(s, "%f %f %f %d/%d %*d", &lstat.lav1, &lstat.lav2, &lstat.lav3, &lstat.running, &lstat.total);
	//printf("matched: %d\n", matched);

	if (matched != 5) { 
		printf("matching failed\n");
		fclose(fileptr);
		return 1; 
	}
	
	fclose(fileptr);

	if (lstat.running <= 0 || lstat.total <= 0) {
	    printf("bad or missing info\n");
	    return 1;
	}

	printf("1: %f, 2: %f, 3: %f\n", lstat.lav1, lstat.lav2, lstat.lav3);
	printf("running/total: %d/%d\n", lstat.running, lstat.total);

	ncores = sysconf(_SC_NPROCESSORS_ONLN);
	if (ncores <= 0) {
		printf("sysconf failed\n");
		return 1;
	}	

	printf("Load/core 1: %f 2: %f 3:%f\n", lstat.lav1/((float)ncores), lstat.lav2/((float)ncores), lstat.lav3/((float)ncores));

	return 0;
}
