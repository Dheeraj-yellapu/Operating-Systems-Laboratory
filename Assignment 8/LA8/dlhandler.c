int detectDL ( int FINISHED[] )
{
   int WORK[MAX_M], i, found;
   char fseq[256], *p;

   printf("\n%100s\n", "Deadlock detection in progress");

   vectorcopy(WORK, AVAILABLE, M);
   vectorclear(FINISHED, N);
   found = 1;
   strcpy(fseq, "Finish sequence:");
   p = fseq + strlen(fseq);

   while (found) {
      found = 0;
      for (i=0; i<N; ++i) {
         if (STATUS[i] == LEFT) { FINISHED[i] = 1; continue; }
         if ( (FINISHED[i] == 0) && (vectorleq(REQUEST[i],WORK,M)) ) {
            vectoradd(WORK, ALLOCATION[i], M);
            FINISHED[i] = 1;
            found = 1;
            p += sprintf(p, " %d", i);
            break;
         }
      }
   }
   printf("%100s\n", fseq);

   found = 0;
   for (i=0; i<M; ++i) {
      if (FINISHED[i] == 0) {
         found = 1;
         break;
      }
   }

   return found;
}

void recoverDL ( int FINISHED[] )
{
   int i, j, TALLOC[MAX_N], MAXALLOC, MAXTHREAD;
   char allocstat[100], *p;

   sprintf(allocstat, "Allocation status:"); p = allocstat + strlen(allocstat);
   MAXALLOC = 0;
   MAXTHREAD= -1;
   for (i=0; i<N; ++i) {
      TALLOC[i] = 0;
      if (FINISHED[i] == 0) {
         for (j=0; j<M; ++j) TALLOC[i] += ALLOCATION[i][j];
         if (TALLOC[i] > MAXALLOC) {
            MAXALLOC = TALLOC[i];
            MAXTHREAD = i;
         }
         p += sprintf(p, " %d:%d", i, TALLOC[i]);
      }
   }
   printf("%100s\n", allocstat);
   if (MAXTHREAD >= 0) {
      printf("%80s", "Preempting resources from worker ");
      printf("%2d", MAXTHREAD);
      printf(" with %2d resources\n", MAXALLOC);
      vectoradd(AVAILABLE, ALLOCATION[MAXTHREAD], M);
      vectorclear(ALLOCATION[MAXTHREAD], M);
      allocreleased();
   }
}

void *hmain ( void *arg )
{
   int deadlock, FINISHED[MAX_N];

   while (1) {
      sleep(1);
      pthread_mutex_lock(&RMTX);
      if (NACTIVE == 0) {
         printf("%100s\n", "All workers left");
         REQTYPE = QUIT;
         pthread_mutex_lock(&SMTX);
         pthread_cond_signal(&SCND);
         pthread_mutex_unlock(&SMTX);
         break;
      }
      deadlock = detectDL(FINISHED);
      while (deadlock) {
         printf("%100s\n", "Deadlock detected");
         recoverDL(FINISHED);
         deadlock = detectDL(FINISHED);
      }
      printf("%100s\n\n", "No deadlock detected");
      pthread_mutex_unlock(&RMTX);
   }
   pthread_exit(NULL);
}
