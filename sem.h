#include <pthread.h>
#ifndef __SEM_H__
#define __SEM_H__

struct sem_t {
	int val;
	pthread_mutex_t mx;
	pthread_cond_t cond;
};
typedef struct sem_t sem_t;


int sem_init(sem_t *s, int value);
int sem_destroy(sem_t *s);

int sem_p(sem_t *s);
int sem_v(sem_t *s);
int sem_tryp(sem_t *s); // 0 on success, -1 if already locked

#endif
