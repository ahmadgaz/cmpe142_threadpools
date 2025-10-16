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

#define NUMBER_OF_THREADS 3

#define TRUE 1

// this represents work that has to be completed by a thread in the pool
typedef struct task task;
struct task
{
    void (*function)(void *p);
    void *data;
    task *next;
};

// the workers
pthread_t workers[NUMBER_OF_THREADS];

// critical section data
int count = 0;
task *head = NULL;

// locking mechanisms
pthread_mutex_t mutex;
sem_t full;

// inserts a new node to the task list
int insert_node(task *t) {
    task *new = (task *)malloc(sizeof(task));
    if (!new) return 1; 

    task *curr = head;
    while (curr)
    {
	if (curr->next) curr = curr->next;
	else 
	{
	    curr = curr->next = new;
	    break;
	}
    };

    if (curr) *curr = *t; 
    else
    {
        head = new;
        *head = *t;
    }

    return 0;
}

// removes a task from the list and returns a pointer to next task
task *remove_node(task **t, int caller) {
    printf("[%d] in remove node\n", caller);
    if (!(*t)) 
    {
        printf("[%d] yomama\n", caller);
        return NULL;
    }

    // transfer the task to stack memory and free the heap memory
    task *curr = *t;
    *t = curr->next;
    free(curr);
    printf("[%d] freed curr\n", caller);
    return *t;
}

// removes head node from the task list and return it's copy
task next_node(int caller) {
    if (!head) exit(1);

    task t = *head;
    remove_node(&head, caller);
    return t;
}


// insert a task into the queue
int enqueue(task t) 
{
    // (1) disable cancellations
    pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, NULL);

    // (2) acquire ownership of the mutex
    printf("waiting for mutex...\n");
    pthread_mutex_lock(&mutex);
    printf("mutex acquired\n");

    // (3) if the queue has an empty slot (i.e., memory remaining for a task), fill it with the new task
    int empty = !insert_node(&t);
    if (empty)
    {
	// (3.1) ...and update count
	count++;
        printf("new task queued (%d remaining)\n", count);
    }

    // (4) release the mutex
    pthread_mutex_unlock(&mutex);
    printf("mutex released\n");

    // (5) enable cancellations
    pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, NULL);

    // (6) if there was no empty slot, return 1 before signaling that a slot has been filled
    if (!empty)
    {
    	fprintf(stderr, "error: no memory left!\n");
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

    // (4) grab the next task from the list
    task t = next_node(ti);

    // (5) update the count
    count--;
    printf("[%d] old task dequeued (%d remaining)\n", ti, count);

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
    task new;
    new.function = somefunction;
    new.data = p;
    new.next = NULL;

    // returns 0 (successful) or 1 (queue is full or some other error occurred)
    return enqueue(new);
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
    // (1) terminate threads
    for (int i = 0; i < NUMBER_OF_THREADS; i++)
    {
	// (1) request thread cancellation (defferred)
	pthread_cancel(workers[i]);
	printf("thread #%d canceled\n", i);

	// (2) wait for thread to terminate cleanly
        pthread_join(workers[i],NULL);
	printf("thread #%d joined successfully\n", i);
    }

    // (2) disable cancellations
    pthread_setcancelstate(PTHREAD_CANCEL_DISABLE, NULL);

    // (3) acquire ownership of the mutex
    printf("waiting for mutex...\n");
    pthread_mutex_lock(&mutex);
    printf("mutex acquired\n");

    // (4) free remaining tasks
    while (head) 
    {
	remove_node(&head, 100);
        printf("freed task successfully\n");
    }

    // (5) release the mutex
    pthread_mutex_unlock(&mutex);
    printf("mutex released\n");

    // (6) enable cancellations
    pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, NULL);
}
