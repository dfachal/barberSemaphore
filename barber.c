#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include "options.h"
#include "sem.h"

#define MAX_S 3
#define MIN_S 1


struct thread_info {
	pthread_t	thread_id;			// id returned by pthread_create()
};

struct args {
	int		personalNum;			// number assigned to barber/cst
	sem_t		*barbersAvailable;		// Barbers semaphore
	sem_t		*cstWaiting;			// Customers waiting semaphore
	int 		*cut_time;			//time it takes to cut hair
	int		*finished;			//will be set to one when all customers are handled
};

void *barberF(void *ptr){
	struct args *args =  ptr;
	int rndTime;
	while(1){
		sem_v(args->barbersAvailable);
		sem_p(args->cstWaiting);
		if(*args->finished)
			pthread_exit(NULL);
		printf("+Barber %d is cutting hair\n",args->personalNum);
		rndTime = (rand() % (MAX_S*1000) + (MIN_S*1000)) * 1000; 					//random time
		//usleep(*args->cut_time);
		usleep(rndTime);
	}
}

void *cstF(void *ptr){
	struct args *args =  ptr;
	sem_v(args->cstWaiting);
	sem_p(args->barbersAvailable);
	printf("-Customer %d is getting a haircut\n",args->personalNum);
	//no need to delay here, no further actions will be taken
	return NULL;
}

void start_threads(struct options opt){
	int i;
	struct thread_info *threads; //could have been an array of threadIDs
	struct args *args;
	sem_t barbersAvailable;
	sem_t cstWaiting;
	int totalThreads = (opt.barbers + opt.customers);
	int finished = 0;
	
	sem_init(&barbersAvailable,0);
	sem_init(&cstWaiting,0);

	printf("creating threads\n");
	threads = malloc(sizeof(struct thread_info) * totalThreads);
	args = malloc(sizeof(struct args) * totalThreads);
	if (!threads || !args) {
		fprintf(stderr, "Memory allocation failed\n");
		exit(1);
	}
	
	
	// in threads and args, the last position is for the buffer print thread

	if (threads == NULL || args==NULL) {
		printf("Not enough memory\n");
		exit(1);
	}

	// create barber threads
	for (i = 0; i < opt.barbers; i++) {
		args[i].personalNum	= i+1;
		args[i].barbersAvailable= &barbersAvailable;
		args[i].cstWaiting	= &cstWaiting;
		args[i].cut_time	= &opt.cut_time;
		args[i].finished	= &finished;


		if ( 0 != pthread_create(&threads[i].thread_id, NULL,
					 barberF, &args[i])) {
			printf("Could not create thread #%d", i);
			exit(1);
		}
	}
		
	// create customer threads
	for (i = opt.barbers; i < totalThreads; i++) {
		args[i].personalNum	= i-opt.barbers+1;
		args[i].barbersAvailable= &barbersAvailable;
		args[i].cstWaiting	= &cstWaiting;
		args[i].cut_time	= &opt.cut_time;
		args[i].finished	= &finished;

		if ( 0 != pthread_create(&threads[i].thread_id, NULL,
					 cstF, &args[i])) {
			printf("Could not create thread #%d", i);
			exit(1);
		}
	}

	// Wait for the customer threads to finish
	for (i = opt.barbers; i < totalThreads; i++)
		pthread_join(threads[i].thread_id, NULL);

	//stop the barber threads
	finished = 1;
	for (i = 0; i < opt.barbers; i++) {
		sem_v(&cstWaiting); //"poison pill", fake customers
	}
	for (i = 0; i < opt.barbers; i++) {
		pthread_join(threads[i].thread_id, NULL);
	}
	//cleanup
	sem_destroy(&barbersAvailable);
	sem_destroy(&cstWaiting);
	free(args);
	free(threads);
	printf("\nAll customers have been handled. Barbershop is closing\n");
}

int main (int argc, char **argv){
	struct options opt;
	
	//random time seed generator
	srand(time(NULL));
	
	// Default values for the options
	opt.barbers = 5;
	opt.customers = 50;
	opt.cut_time  = 1000000; // <-- no longer used

	read_options(argc, argv, &opt);
	start_threads(opt);

	exit (0);
}
