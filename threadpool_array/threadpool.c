/**
 * Implementation of thread pool.
 */

#include <pthread.h>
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
    // (1) acquire ownership of the mutex
    pthread_mutex_lock(&mutex);

    int empty = count != QUEUE_SIZE;

    // (2) if the queue has an empty slot, fill it with the new task
    if (empty)
    {
	    // (2.1) if so, update that slot in the shared buffer
    	work_buffer[in] = t;

	    // (2.2) update other shared data (in & count)
    	in = (in + 1) % QUEUE_SIZE;
	    count++;
    }

    // (3) release the mutex
    pthread_mutex_unlock(&mutex);

    // (4) if there was no empty slot, return 1 before signaling that a slot has been filled
    if (!empty)
    {
        // Commented bc/ fprintf is cancellation point. Use the debug file.
    	// fprintf(stderr, "error: queue is full!\n");
        return 1;
    }
    
    sem_post(&full);
    return 0;
}

// remove a task from the queue
task dequeue() 
{
    // (1) wait until there is a full slot (otherwise the queue is empty)
    sem_wait(&full);

    // (2) acquire ownership of mutex
    pthread_mutex_lock(&mutex);

    // (3) grab the next task from the buffer
    task t = work_buffer[out];

    // (4) update the shared data (out & count)
    out = (out + 1) % QUEUE_SIZE;
    count--;

    // (5) release the mutex
    pthread_mutex_unlock(&mutex);

    return t;
}

// the worker thread in the thread pool
void *worker(void *param)
{
    // execute the task
    task next;
    while (TRUE) {
	    // (1) dequeue the task
	    next = dequeue();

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
	    execute(next.function, next.data);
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
    // initialize the locking mechanisms
    pthread_mutex_init(&mutex,NULL);
    sem_init(&full,0,0);

    // initialize each worker thread
    for (int i = 0; i < NUMBER_OF_THREADS; i++)
    {
        pthread_create(&workers[i],NULL,worker,NULL);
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
	    // (2) wait for thread to terminate cleanly
        pthread_join(workers[i],NULL);
    }
}
