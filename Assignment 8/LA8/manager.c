#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>

#include "genvector.c"
#include "global.c"
#include "worker.c"
#include "dlhandler.c"

void gentotal ( int m )
{
   int i;

   for (i=0; i<m; ++i)
      AVAILABLE[i] = TOTAL[i] = MIN_INSTANCE + rand() % (MAX_INSTANCE - MIN_INSTANCE + 1);
   printf("                            TOTAL = "); printvector(AVAILABLE, m);
}

void tryallocate ( int w )
{
   if (vectorleq(REQUEST[w], AVAILABLE, M)) {
      vectoradd(ALLOCATION[w], REQUEST[w], M);
      vectorsub(AVAILABLE, REQUEST[w], M);
      vectorclear(REQUEST[w], M);
      printf("Worker %2d granted request\n", w);
      printf("                        AVAILABLE = "); printvector(AVAILABLE, M);

      pthread_mutex_lock(&AMTX);
      pthread_cond_signal(&ACND);
      pthread_mutex_unlock(&AMTX);

      pthread_mutex_lock(&WMTX[w]);
      pthread_cond_signal(&WCND[w]);
      pthread_mutex_unlock(&WMTX[w]);
   } else {
      RQ = enqueue(RQ,w);
      printf("Worker %2d has to wait\n", w);
      printf("        Workers waiting: "); printqueue(RQ);

      pthread_mutex_lock(&AMTX);
      pthread_cond_signal(&ACND);
      pthread_mutex_unlock(&AMTX);
   }
}

void allocreleased ( )
{
   node *p, *q = NULL;
   int w;

   p = RQ.front;
   while (p) {
      w = p -> w;
      if (vectorleq(REQUEST[w], AVAILABLE, M)) {
         printf("Worker %2d granted pending request   ", w); printvector(REQUEST[w], M);
         vectoradd(ALLOCATION[w], REQUEST[w], M);
         vectorsub(AVAILABLE, REQUEST[w], M);
         vectorclear(REQUEST[w], M);
         pthread_mutex_lock(&WMTX[w]);
         pthread_cond_signal(&WCND[w]);
         pthread_mutex_unlock(&WMTX[w]);
         printf("                        AVAILABLE = "); printvector(AVAILABLE, M);

         if (q == NULL) {
            p = p -> next;
            free(RQ.front);
            RQ.front = p;
            if (RQ.front == NULL) RQ.back = NULL;
         } else {
            q -> next = p -> next;
            free(p);
            p = q -> next;
            if (p == NULL) RQ.back = q;
         }
      } else {
         q = p; p = p -> next;
      }
   }
}

void release ( int w )
{
   vectorsub(ALLOCATION[w], RELEASE[w], M);
   vectoradd(AVAILABLE, RELEASE[w], M);
   vectorclear(RELEASE[w], M);
   printf("                        AVAILABLE = "); printvector(AVAILABLE, M);

   printf("        Workers waiting: "); printqueue(RQ);
   allocreleased();

   pthread_mutex_lock(&AMTX);
   pthread_cond_signal(&ACND);
   pthread_mutex_unlock(&AMTX);
}

int main ( int argc, char *argv[] )
{
   int i, j, warg[MAX_N];

   M = (argc > 1) ? atoi(argv[1]) : 8;
   N = (argc > 2) ? atoi(argv[2]) : 16;
   R = (argc > 3) ? atoi(argv[3]) : 32;
   NACTIVE = N;

   srand((unsigned int)time(NULL));
   gentotal(M);
   for (i=0; i<N; ++i) {
      WMTX[i] = (pthread_mutex_t)PTHREAD_MUTEX_INITIALIZER;
      WCND[i] = (pthread_cond_t)PTHREAD_COND_INITIALIZER;
      for (j=0; j<M; ++j) ALLOCATION[i][j] = REQUEST[i][j] = RELEASE[i][j] = 0;
   }

   for (i=0; i<N; ++i) {
      warg[i] = i;
      pthread_create(TID + i, NULL, wmain, (void *)(warg + i));
   }

   pthread_create(&HTID, NULL, hmain, NULL);

   pthread_mutex_lock(&SMTX);
   while (1) {
      pthread_cond_wait(&SCND, &SMTX);
      if (REQTYPE == ALLOCATION_REQ) {
         tryallocate(REQFROM);
      } else if (REQTYPE == RELEASE_REQ) {
         release(REQFROM);
      } else if (REQTYPE == QUIT) {
         break;
      }
   }
   pthread_mutex_unlock(&SMTX);

   for (i=0; i<N; ++i) pthread_join(TID[i], NULL);
   pthread_join(HTID, NULL);
   pthread_exit(NULL);
}
