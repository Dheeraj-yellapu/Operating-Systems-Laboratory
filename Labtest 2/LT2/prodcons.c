#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

#define MAX_PROD 100
#define MAX_CONS 100
#define MAX_BUFF_SIZE 100

pthread_mutex_t MTX = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t FULL = PTHREAD_COND_INITIALIZER;
pthread_cond_t EMPTY = PTHREAD_COND_INITIALIZER;
int s = 16, p = 10, c = 7;

int B[MAX_BUFF_SIZE], front, back, n;

void *pmain ( void *arg )
{
   int myid, i, item, firsttime;

   myid = *((int *)arg);
   for (i=0; i<c; ++i) {
      item = rand() % 1000;

      pthread_mutex_lock(&MTX);
      firsttime = 1;
      while (n == s) {
         if (firsttime) printf("Producer %d waits (item = %d) because buffer is full\n", myid, item);
         else printf("Producer %d waits again (item = %d) because buffer is full\n", myid, item);
         firsttime = 0;
         pthread_cond_wait(&FULL,&MTX);
      }
      back = (back + 1) % s;
      B[back] = item;
      ++n;
      printf("Producer %d writes %d to B[%d]\n", myid, item, back);
      pthread_cond_signal(&EMPTY);
      pthread_mutex_unlock(&MTX);
   }
   pthread_exit(NULL);
}

void *cmain ( void *arg )
{
   int myid, i, item, firsttime;

   myid = *((int *)arg);
   for (i=0; i<p; ++i) {
      pthread_mutex_lock(&MTX);
      firsttime = 1;
      while (n == 0) {
         if (firsttime) printf("\t\tConsumer %d waits because buffer is empty\n", myid);
         else printf("\t\tConsumer %d waits again because buffer is empty\n", myid);
         firsttime = 0;
         pthread_cond_wait(&EMPTY,&MTX);
      }
      item = B[front];
      printf("\t\tConsumer %d reads %d from B[%d]\n", myid, item, front);
      front = (front + 1) % s;
      --n;
      pthread_cond_signal(&FULL);
      pthread_mutex_unlock(&MTX);
   }
   pthread_exit(NULL);
}

int main ( int argc, char *argv[] )
{
   int i;
   pthread_t PTID[MAX_PROD], CTID[MAX_CONS];
   int parg[MAX_PROD], carg[MAX_CONS];

   if (argc > 1) s = atoi(argv[1]);
   if (argc > 2) p = atoi(argv[2]);
   if (argc > 3) c = atoi(argv[3]);

   n = 0; front = 0; back = s-1;

   for (i=0; i<p; ++i) {
      parg[i] = i + 1;
      pthread_create(PTID + i, NULL, pmain, (void *)(parg + i));
   }
   for (i=0; i<c; ++i) {
      carg[i] = i + 1;
      pthread_create(CTID + i, NULL, cmain, (void *)(carg + i));
   }

   for (i=0; i<p; ++i) pthread_join(PTID[i],NULL);
   for (i=0; i<c; ++i) pthread_join(CTID[i],NULL);

   pthread_exit(NULL);

   exit(0);
}
