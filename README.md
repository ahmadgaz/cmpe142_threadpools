# Run

Source files:

- `ta_student.c` (implementation of TA and student logic)

Makefile

To run the make file, enter `make`

To run the example program, enter `./ta_student`

# Implementation

This program simulates the sleeping TA problem using threads, one bounded FIFO waiting queue, mutexes, and semaphores.

## How it works

* Students (threads) alternate between “programming” (sleep) and requesting help.
* If there’s room in the hallway + office (NUM_OF_SPOTS = NUM_OF_CHAIRS + NUM_OF_TAS), a student enqueues itself under a global mutex, signals the counting semaphore `student`, then waits on its own semaphore `helped`.
* If the queue is full, the student goes back to programming and tries later.
* TAs (threads) block on `sem_wait(&student)`.
* When awakened, a TA dequeues the next tutee under the mutex, locks that tutee’s private mutex `mut`, computes the square of the query (simulating help), sleeps briefly, stores the result, unlocks, and posts the tutee’s `helped` semaphore.

# Notes

Data structures include:
* A circular queue `tutee_p_queue[]` with indices `last` and `next` plus `waiting` count.
* Per-student context `tutee_ctx[]` holding `query`, `helped`, and `mut`.

Synchronization/locking:
* One global `pthread_mutex_t mutex` for queue/counters.
* One counting semaphore `student` for “students waiting.”
* Per-student semaphores and mutexes result processing.
