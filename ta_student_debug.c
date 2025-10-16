/**
 * A program where TAs help students do squares
 * of random numbers.
 */
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <stdint.h>
#include <unistd.h>

#define NUM_OF_CHAIRS 1
#define NUM_OF_TAS 1
#define NUM_OF_SPOTS (NUM_OF_CHAIRS + NUM_OF_TAS)
#define NUM_OF_STUDENTS 3

typedef struct
{
   int query;
   sem_t helped;
   pthread_mutex_t mut;
}
tutee;

// workers
pthread_t students[NUM_OF_STUDENTS];
pthread_t tas[NUM_OF_TAS];

// cs data
int last = 0;
int next = 0;
int waiting = 0;
tutee tutee_ctx[NUM_OF_STUDENTS];
tutee *tutee_p_queue[NUM_OF_SPOTS];

// locking mechanisms
sem_t student;
pthread_mutex_t mutex;

// student worker
void *student_worker(void *param)
{
    // disable cancellations for debug
    pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, NULL);

    int ti = (int)(intptr_t)param;
    printf("[s%d] arriving to campus\n",ti);
    tutee *s;

    printf("[s%d] waiting for mutex...\n",ti);
    pthread_mutex_lock(&mutex);
    printf("[s%d] mutex acquired\n",ti);

    s = &tutee_ctx[next];
    next = (next + 1) % NUM_OF_STUDENTS;
    sem_init(&(s->helped),0,0);
    printf("[s%d] helped semaphore initialized\n",ti);
    pthread_mutex_init(&(s->mut),NULL);
    printf("[s%d] tutee mut initialized\n",ti);

    pthread_mutex_unlock(&mutex);
    printf("[s%d] mutex released\n",ti);

    int is_spot_open;
    int result = 3;
    while (1)
    {
        /* programming */
        printf("[s%d] programming (%ds)...\n",ti,result%5);
        sleep(result % 5);
        printf("[s%d] student needs help\n",ti);

        // (1) check for ta/chair
        printf("[s%d] waiting for mutex...\n",ti);
        pthread_mutex_lock(&mutex);
        printf("[s%d] mutex acquired\n",ti);

        is_spot_open = waiting != NUM_OF_SPOTS;
        if (!is_spot_open) {
            printf("[s%d] no spot available :(\n",ti);
            pthread_mutex_unlock(&mutex);
            printf("[s%d] mutex released\n",ti);
            continue;
        }

        /* queueing */
        printf("[s%d] student preparing query\n",ti);
        s->query = rand() % 5;
        printf("[s%d] q = %d\n",ti,s->query);
        tutee_p_queue[last] = s;
        printf("[s%d] new tutee #%d\n",ti,last);
        last = (last + 1) % NUM_OF_SPOTS;
        waiting++;
        printf("[s%d] next spot #%d (%d remaining)\n",ti,last,waiting);

        
        pthread_mutex_unlock(&mutex);
        printf("[s%d] mutex released\n",ti);
        sem_post(&student);
        printf("[s%d] woke up a ta\n",ti);

        // (2) wait for ta help
        printf("[s%d] wait for help...\n",ti);

        // reenable cancellations
        pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, NULL);

        sem_wait(&(s->helped));

        // disable cancellations for debug
        pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, NULL);

        printf("[s%d] helped :)\n",ti);
        pthread_testcancel();
        printf("[s%d] waiting for tutee mut...\n",ti);
        pthread_mutex_lock(&(s->mut));
        printf("[s%d] tutee mut acquired\n",ti);
        
        /* learning */
        printf("[s%d] learning\n",ti);
        result = s->query;
        printf("[s%d] result = %d\n",ti,result);
        
        pthread_mutex_unlock(&(s->mut));
        printf("[s%d] tutee mut released\n",ti);
    }

    // reenable cancellations
    pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, NULL);
}

// ta worker
void *ta_worker(void *param)
{
    // disable cancellations for debug
    pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, NULL);

    int ti = (int)(intptr_t)param;
    printf("[ta%d] clocking in to work\n",ti);

    tutee *s;
    int q;
    int slp;
    while (1) 
    {
        // (1) awakened/checked hallway
        printf("[ta%d] sleeping zzz...\n",ti);

        // reenable cancellations
        pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, NULL);

        sem_wait(&student);

        // disable cancellations for debug
        pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, NULL);

        printf("[ta%d] awakened by student\n",ti);
        pthread_testcancel();
        printf("[ta%d] waiting for mutex...\n",ti);
        pthread_mutex_lock(&mutex);
        printf("[ta%d] mutex acquired\n",ti);

        // (2) let in next student
        printf("[ta%d] 'come in!'\n",ti);
        s = tutee_p_queue[next];
        printf("[ta%d] curr tutee #%d\n",ti,next);
        next = (next + 1) % NUM_OF_SPOTS;
        waiting--;
        printf("[ta%d] next tutee #%d (%d remaining)\n",ti,next,waiting);

        pthread_mutex_unlock(&mutex);
        printf("[ta%d] mutex released\n",ti);
        
        // (3) help student
        printf("[ta%d] waiting for tutee mut...\n",ti);
        pthread_mutex_lock(&(s->mut));
        printf("[ta%d] tutee mut acquired\n",ti);

        /* helping */
        slp = rand() % 5;
        printf("[ta%d] help student (%ds)...\n",ti,slp);
        q = s->query;
        s->query = q * q;
        sleep(slp);
        printf("[ta%d] q = %d, q^2 = %d\n",ti,q,s->query);
        
        pthread_mutex_unlock(&(s->mut));
        printf("[ta%d] tutee mut released\n",ti);
        sem_post(&(s->helped));

        /* sleeping */
    }

    // reenable cancellations
    pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, NULL);
}

int main()
{
    printf("starting program\n");
    srand(time(NULL));
    sem_init(&student,0,0);
    printf("student semaphore initialized\n");
    pthread_mutex_init(&mutex,NULL);
    printf("mutex initialized\n");

    // create threads
    for (int i = 0; i < NUM_OF_STUDENTS; i++) 
    {
        pthread_create(&students[i],NULL,student_worker,(void*)(intptr_t)i);
        printf("student thread #%d initialized\n", i);
    }
    for (int i = 0; i < NUM_OF_TAS; i++) 
    {
        pthread_create(&tas[i],NULL,ta_worker,(void*)(intptr_t)i);
        printf("ta thread #%d initialized\n", i);
    }

    // schleep
    sleep(30);

    // cancel threads
    printf("canceling threads\n");
    for (int i = 0; i < NUM_OF_STUDENTS; i++) 
    {
        pthread_cancel(students[i]);
        printf("student thread #%d canceled\n", i);
        pthread_join(students[i],NULL);
        printf("student thread #%d joined\n", i);
    }
    for (int i = 0; i < NUM_OF_TAS; i++) 
    {
        pthread_cancel(tas[i]);
        printf("ta thread #%d canceled\n", i);
        pthread_join(tas[i],NULL);
        printf("ta thread #%d joined\n", i);
    }

    return 0;
}
