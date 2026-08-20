void *wmain ( void *arg )
{
   int W, reqtype, status, firsttime = 1, nreq = 0;

   W = *((int *)arg);
   STATUS[W] = ACTIVE;

   while (1) {
      usleep(200000 + rand() % 300000);
      if (firsttime) { reqtype = ALLOCATION_REQ; firsttime = 0; }
      else if (nreq == R) { reqtype = RELEASE_REQ; }
      else { reqtype = (rand() % 3) ? RELEASE_REQ : ALLOCATION_REQ; }
      pthread_mutex_lock(&RMTX);
      if (reqtype == ALLOCATION_REQ) {
         status = genallocationreq(TOTAL, ALLOCATION[W], REQUEST[W], M);
         if (status) {
            printf("Worker %2d makes allocation request  ", W);
            printvector(REQUEST[W],M);
         }
      } else if (reqtype == RELEASE_REQ) {
         if (nreq == R) {
            vectorcopy(RELEASE[W], ALLOCATION[W], M);
            status = 2;
            printf("\tWorker %2d going to quit\n", W);
            printf("\tReleasing allocation        ");
            printvector(RELEASE[W],M);
         } else {
            status = genreleasereq(ALLOCATION[W], RELEASE[W], M);
            if (status) {
               printf("Worker %2d makes release request     ", W);
               printvector(RELEASE[W],M);
            }
         }
      }
      if (status == 0) { pthread_mutex_unlock(&RMTX); continue; }
      ++nreq;
      REQFROM = W;
      REQTYPE = reqtype;
      pthread_mutex_lock(&AMTX);
      pthread_mutex_lock(&WMTX[W]);
      pthread_mutex_lock(&SMTX);
      pthread_cond_signal(&SCND);
      pthread_mutex_unlock(&SMTX);
      pthread_cond_wait(&ACND, &AMTX);
      pthread_mutex_unlock(&AMTX);
      if (status == 2) { --NACTIVE; STATUS[W] = LEFT; }
      pthread_mutex_unlock(&RMTX);

      if (status == 2) break;
      
      if (reqtype == ALLOCATION_REQ) pthread_cond_wait(&WCND[W], &WMTX[W]);
      pthread_mutex_unlock(&WMTX[W]);
   }
   pthread_exit(NULL);
}
