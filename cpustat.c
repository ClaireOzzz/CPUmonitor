#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct cpustats {
	int core;
	unsigned long long user;
	unsigned long long nice;
	unsigned long long system;
	unsigned long long idle;
	unsigned long long iowait;
	unsigned long long irq;
	unsigned long long softirq;
} cpustats;

int main(void) {
	// fopen & fgets
	FILE *fileptr = fopen("/proc/stat", "r");
	if (!fileptr) { 
		printf("failed to open\n");
		return EXIT_FAILURE; 
	}
	
	char s[64]; // FIX
	char buf[] = "cpu";
	size_t sz = sizeof(cpustats);
	cpustats *sptr = malloc(sz);
	if (!sptr) {
		fclose(fileptr);
		return EXIT_FAILURE;
	}

	//struct cpustats stats[16];
	int c = 0;
	while (fgets(s, sizeof(s), fileptr)) {
		if (!memcmp(s, &buf, sizeof(buf)-1)) {
			printf("%s", s);

			if (c != 0) {
				cpustats *rptr = realloc(sptr, sz * (c + 1));
				if(!rptr) { 
					fclose(fileptr);
					return EXIT_FAILURE; 
				}
				cpustats *head = rptr + c;
				int matched = sscanf(s, "cpu%d %llu %llu %llu %llu %llu %llu %llu",  
                                         &head->core, &head->user, &head->nice, &head->system, 
                                         &head->idle, &head->iowait, &head->irq, &head->softirq);
				
				sptr = rptr;
				
				if (matched != 8 || !rptr) {
                                	printf("match or rptr wrong\n");
                                 	fclose(fileptr);
                                 	return EXIT_FAILURE;
                         	}
			}	
			else {
				int matched = sscanf(s, "cpu %llu %llu %llu %llu %llu %llu %llu",
					&sptr->user, &sptr->nice, &sptr->system,
					&sptr->idle, &sptr->iowait, &sptr->irq, &sptr->softirq);
				sptr->core = 0;
				if (matched != 7) {         
                                         printf("missing matches in first line\n");
                                         fclose(fileptr);
                                         return EXIT_FAILURE;
                                 }
			}

			/*int matched = sscanf(s, "cpu%llu %llu %llu %llu %llu %llu %llu %llu", 
					&stats[c].core, &stats[c].user,
					&stats[c].nice, &stats[c].system, &stats[c].idle,
					&stats[c].iowait, &stats[c].irq, &stats[c].softirq);
			*/

			c++;	
		}
	}

	// close file
	fclose(fileptr);
	free(sptr);
	printf("the end\n");

	return 0;
} 
