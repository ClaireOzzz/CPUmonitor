#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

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


double cpuUsage(const cpustats* s1, const cpustats* s2) {
	double total1 = (double)(s1->user + s1->nice + s1->system + s1->idle +
			s1->iowait + s1->irq + s1->softirq);
	double total2 = (double)(s2->user + s2->nice + s2->system + s2->idle +
			s2->iowait + s2->irq + s2->softirq);
	if (total2 - total1 == 0) { return 0; }
	return 1 - ((s2->idle - s1->idle) / (total2 - total1));
}

cpustats* getStats(int *c) {
	// fopen & fgets
	FILE *fileptr = fopen("/proc/stat", "r");
	if (!fileptr) { 
		printf("failed to open\n");
		return NULL;
	}
	
	char s[219]; // calculated for max number of digits for a cpu proc line (assume cpu1024 is possible)
		     // size of s should also account for the \0 addeded by fgets later, so +1

	size_t sz = sizeof(cpustats);
	cpustats *sptr = malloc(sz);
	if (!sptr) {
		printf("sptr is null");
		if (fileptr) { fclose(fileptr); }
		return NULL;
	}
	
	*c = 0;
	while (fgets(s, sizeof(s), fileptr)) {
		if (!strncmp(s, "cpu", 3)) {
			//printf("%s", s);
			cpustats* head = sptr;
			
			if (*c != 0) {
				cpustats *rptr = realloc(sptr, sz * (*c + 1));
				if(!rptr) { 
					printf("rptr is null");
					goto cleanup;
				}
				head = rptr + *c;
				sptr = rptr;
				int matched = sscanf(s, "cpu%d %llu %llu %llu %llu %llu %llu %llu",  
                                  &head->core, &head->user, &head->nice, &head->system, 
                                  &head->idle, &head->iowait, &head->irq, &head->softirq);
				if (matched != 8) {         
                                 printf("missing matches in first line\n");
				 goto cleanup;
			}
			}	
			else{
				head->core = -1;
				int matched = sscanf(s, "cpu %llu %llu %llu %llu %llu %llu %llu",  
					&head->user, &head->nice, &head->system, 
				 	&head->idle, &head->iowait, &head->irq, &head->softirq);
				if (matched != 7) {         
                                 	printf("missing matches in first line\n");
					goto cleanup;
				}
			}	

			*c = *c + 1;	
		}
		else { goto cleanup; }
	}


cleanup:
	if (fileptr) { fclose(fileptr); }
	if (!sptr) { return NULL; }
	return sptr;
}


int main(void) {	

	int c1 =0, c2 = 0;
	
	cpustats* stat1 = NULL;
	cpustats* stat2 = NULL;
	double* usages = NULL;
	
	stat1 = getStats(&c1);

	if (!stat1 || c1 == 0) {
                printf("failed to get samples\n");      
                goto main_cleanup;
	}
	usages = calloc(c1, sizeof(double));
	if (!usages) {
        	printf("calloc for usages failed\n");
            	goto main_cleanup;
	}

	while(1) {
		sleep(1);
		stat2 = getStats(&c2);

		if (!stat2 || c2 == 0 || c1 != c2) {
			printf("failed to get samples\n");
			goto main_cleanup;
		}
		
		printf("c: %d\n", c1);
		for (int i=0; i < c1; i++) {
	        	usages[i] = cpuUsage(stat1 + i, stat2 + i);
        		printf("core %d: %lf\n", i-1, usages[i]);
       		}
		free(stat1);
		stat1 = stat2;
		stat2 = NULL;
	}

main_cleanup:
	free(stat1);
	free(stat2);
	free(usages);
	printf("main over\n");
	return 0;
} 
