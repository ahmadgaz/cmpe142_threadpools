# makefile for ta_student 

CC=gcc
CFLAGS=-Wall
PTHREADS=-lpthread

all: ta_student ta_student_debug

ta_student: ta_student.o
	$(CC) $(CFLAGS) -o ta_student ta_student.o $(PTHREADS)

ta_student_debug: ta_student_debug.o
	$(CC) $(CFLAGS) -o ta_student_debug ta_student_debug.o $(PTHREADS)

ta_student.o: ta_student.c
	$(CC) $(CFLAGS) -c ta_student.c $(PTHREADS)

ta_student_debug.o: ta_student_debug.c
	$(CC) $(CFLAGS) -c ta_student_debug.c $(PTHREADS)

clean:
	rm -rf *.o
	rm -rf ta_student
	rm -rf ta_student_debug

