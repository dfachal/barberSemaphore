#include "sem.h"

int sem_init(sem_t *s, int value) {
	s->val = value;
	pthread_mutex_init(&s->mx,NULL);
	pthread_cond_init(&s->cond,NULL);
	return 0;
}

int sem_destroy(sem_t *s) {
	pthread_mutex_destroy(&s->mx);
	pthread_cond_destroy(&s->cond);
	return 0;
}

int sem_p(sem_t *s) { //wait
	pthread_mutex_lock(&s->mx);
	while(s->val <= 0)
		pthread_cond_wait(&s->cond, &s->mx);
	s->val--;
	pthread_mutex_unlock(&s->mx);
	return 0;
}

int sem_v(sem_t *s) { //signal
	pthread_mutex_lock(&s->mx);		
	s->val++;
	pthread_cond_signal(&s->cond);
	pthread_mutex_unlock(&s->mx);
	return 0;
}

int sem_tryp(sem_t *s) { // 0 on success, -1 if already locked
	pthread_mutex_lock(&s->mx);
	if(s->val <= 0){
		pthread_mutex_unlock(&s->mx);
		return -1;
	}
	s->val--;
	pthread_mutex_unlock(&s->mx);
	return 0;
}
