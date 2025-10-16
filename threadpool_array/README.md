# Run

Source files:

- `client.c` (client program that uses thread pool)

- `threadpool.c` (implementation of thread pool)

- `threadpool.h` (header file containing function prototypes)

Makefile

To run the make file, enter `make`

To run the example program, enter `./example`

# Implementation

This is a fixed-size thread pool with a bounded FIFO task queue.

## How it works

* A task is a function pointer plus a `void*` arg. Producers call `pool_submit(fn, arg)`.
* Tasks are placed into a ring buffer guarded by `pthread_mutex_t mutex`.
* A counting semaphore `full` tracks how many queued items exist. Workers block on `sem_wait(&full)`, pop one task under the mutex, then run it.
* `enqueue` is non-blocking: if the buffer is full, it returns 1 (task rejected) instead of waiting.

## API

* `pool_init()` — initializes `mutex`, `full`, and spawns `NUMBER_OF_THREADS` workers.
* `pool_submit(fn, arg)` — attempts to queue a task; returns 0 on success, 1 if the queue is full.
* `pool_shutdown()` — cancels and joins all workers.
* `execute(fn, arg)` — helper that invokes the function pointer.

# Notes

* Immediate failure on a full queue (no `empty` semaphore). Callers may retry or drop work.
* Cancellation is deferred. Workers are cancelled at safe points (e.g., during `sem_wait`). A task already dequeued will run to the next cancellation point; if you add an explicit cancellation check after dequeue, you must handle re-queuing yourself.
