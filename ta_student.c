/**
 * A program where TAs help students do squares
 * of random numbers.
 */
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>

#define NUM_OF_CHAIRS 3
#define NUM_OF_TAS 1
#define NUM_OF_SPOTS (NUM_OF_CHAIRS + NUM_OF_TAS)
#define NUM_OF_STUDENTS 10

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
    tutee *s;

    pthread_mutex_lock(&mutex);
    s = &tutee_ctx[next];
    next = (next + 1) % NUM_OF_STUDENTS;
    sem_init(&(s->helped),0,0);
    pthread_mutex_init(&(s->mut),NULL);
    pthread_mutex_unlock(&mutex);

    int is_spot_open;
    int result = 3;
    while (1)
    {
        /* programming */
        sleep(result % 5);

        // (1) check for ta/chair
        pthread_mutex_lock(&mutex);

        is_spot_open = waiting != NUM_OF_SPOTS;
        if (!is_spot_open) {
            pthread_mutex_unlock(&mutex);
            continue;
        }

        /* queueing */
        s->query = rand() % 5;
        tutee_p_queue[last] = s;
        last = (last + 1) % NUM_OF_SPOTS;
        waiting++;
        
        pthread_mutex_unlock(&mutex);
        sem_post(&student);

        // (2) wait for ta help
        sem_wait(&(s->helped));
        pthread_mutex_lock(&(s->mut));
        
        /* learning */
        result = s->query;
        
        pthread_mutex_unlock(&(s->mut));
    }
}

// ta worker
void *ta_worker(void *param)
{
    tutee *s;
    int q;
    while (1) 
    {
        // (1) awakened/checked hallway
        sem_wait(&student);
        pthread_mutex_lock(&mutex);

        // (2) let in next student
        s = tutee_p_queue[next];
        next = (next + 1) % NUM_OF_SPOTS;
        waiting--;

        pthread_mutex_unlock(&mutex);
        
        // (3) help student
        pthread_mutex_lock(&(s->mut));

        /* helping */
        q = s->query;
        s->query = q * q;
        sleep(rand() % 5);
        
        pthread_mutex_unlock(&(s->mut));
        sem_post(&(s->helped));

        /* sleeping */
    }
}

int main()
{
    srand(time(NULL));
    sem_init(&student,0,0);
    pthread_mutex_init(&mutex,NULL);

    // create threads
    for (int i = 0; i < NUM_OF_STUDENTS; i++) pthread_create(&students[i],NULL,student_worker,NULL);
    for (int i = 0; i < NUM_OF_TAS; i++) pthread_create(&tas[i],NULL,ta_worker,NULL);

    // schleep
    sleep(30);

    // cancel threads
    for (int i = 0; i < NUM_OF_STUDENTS; i++) 
    {
        pthread_cancel(students[i]);
        pthread_join(students[i],NULL);
    }
    for (int i = 0; i < NUM_OF_TAS; i++) 
    {
        pthread_cancel(tas[i]);
        pthread_join(tas[i],NULL);
    }

    return 0;
}
