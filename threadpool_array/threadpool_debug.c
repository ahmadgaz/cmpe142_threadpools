/**
 * Implementation of thread pool.
 * I added print statements throughout the code to verify functionality.
 */

#include <pthread.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdio.h>
#include <semaphore.h>
#include "threadpool.h"

#define QUEUE_SIZE 10
#define NUMBER_OF_THREADS 3

#define TRUE 1

// this represents work that has to be completed by a thread in the pool
typedef struct 
{
    void (*function)(void *p);
    void *data;
}
task;

// the workers
pthread_t workers[NUMBER_OF_THREADS];

// critical section data
int in = 0;
int out = 0;
int count = 0;
task work_buffer[QUEUE_SIZE];

// locking mechanisms
pthread_mutex_t mutex;
sem_t full;

// insert a task into the queue
int enqueue(task t) 
{
    // (1) disable cancellations
    pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, NULL);

    // (2) acquire ownership of the mutex
    printf("waiting for mutex...\n");
    pthread_mutex_lock(&mutex);
    printf("mutex acquired\n");

    int empty = count != QUEUE_SIZE;

    // (3) if the queue has an empty slot, fill it with the new task
    if (empty)
    {
	// (3.1) if so, update that slot in the shared buffer
    	work_buffer[in] = t;

	// (3.2) update other shared data (in & count)
    	printf("new task queued #%d\n", in);
    	in = (in + 1) % QUEUE_SIZE;
	    count++;
        printf("next slot #%d (%d remaining)\n", in, count);
    }

    // (4) release the mutex
    pthread_mutex_unlock(&mutex);
    printf("mutex released\n");

    // (5) enable cancellations
    pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, NULL);

    // (6) if there was no empty slot, return 1 before signaling that a slot has been filled
    if (!empty)
    {
    	fprintf(stderr, "error: queue is full!\n");
        return 1;
    }
    
    sem_post(&full);
    return 0;
}

// remove a task from the queue
task dequeue(int ti) 
{
    // (1) wait until there is a full slot (otherwise the queue is empty)
    printf("[%d] waiting for task...\n", ti);
    sem_wait(&full);

    // (2) disable cancellations
    pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, NULL);

    // (3) acquire ownership of mutex
    printf("[%d] waiting for mutex...\n", ti);
    pthread_mutex_lock(&mutex);
    printf("[%d] mutex acquired\n", ti);

    // (4) grab the next task from the buffer
    task t = work_buffer[out];

    // (5) update the shared data (out & count)
    printf("[%d] old task dequeued #%d\n", ti, out);
    out = (out + 1) % QUEUE_SIZE;
    count--;
    printf("[%d] next slot #%d (%d remaining)\n", ti, out, count);

    // (6) release the mutex
    pthread_mutex_unlock(&mutex);
    printf("[%d] mutex released\n", ti);

    // (7) enable cancellations
    pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, NULL);

    return t;
}

// the worker thread in the thread pool
void *worker(void *param)
{
    int ti = (int)(intptr_t)param;
    printf("[%d] worker starting\n", ti);

    // execute the task
    task next;
    while (TRUE) {
	    // (1) dequeue the task
	    next = dequeue(ti);

        /* Observation:
	     * If we don't test for a cancellation at this point, cancellation is
	     * deffered until after execution of the function (i.e., the next sem_wait
	     * call). If the function runs long, the cancellation will take long. If
	     * the function calls a blocking system call that is a cancellation point,
	     * then the thread terminates.
	     *
	     * However, if we do test for a cancellation, the dequeued task is abandoned.
	     * Unless the user implements a way to determine whether their task completed or not and
	     * re-queue the task if not, then the task is lost forever.
	     */

	    // (2) execute the task
    	printf("[%d] executing task\n", ti);
	    execute(next.function, next.data);
    	printf("[%d] task executed successfully\n", ti);
    }

    pthread_exit(0);
}

/**
 * Executes the task provided to the thread pool
 */
void execute(void (*somefunction)(void *p), void *p)
{
    (*somefunction)(p);
}

/**
 * Submits work to the pool.
 */
int pool_submit(void (*somefunction)(void *p), void *p)
{
    task next;
    next.function = somefunction;
    next.data = p;

    // returns 0 (successful) or 1 (queue is full or some other error occurred)
    return enqueue(next);
}

// initialize the thread pool
void pool_init(void)
{
    printf("pool_init() starting\n");

    // initialize the locking mechanisms
    pthread_mutex_init(&mutex,NULL);
    printf("mutex initialized\n");
    sem_init(&full,0,0);
    printf("full semaphore initialized\n");

    // initialize each worker thread
    for (int i = 0; i < NUMBER_OF_THREADS; i++)
    {
        // pass i to the worker (used to identify thread in the debug logs)
        pthread_create(&workers[i],NULL,worker,(void*)(intptr_t)i);
	    printf("thread #%d initialized\n", i);
    }
}

// shutdown the thread pool
void pool_shutdown(void)
{
    // terminate threads
    for (int i = 0; i < NUMBER_OF_THREADS; i++)
    {
	    // (1) request thread cancellation (defferred)
	    pthread_cancel(workers[i]);
	    printf("thread #%d canceled\n", i);

	    // (2) wait for thread to terminate cleanly
        pthread_join(workers[i],NULL);
	    printf("thread #%d joined successfully\n", i);
    }
}
