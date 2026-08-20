void *wmain ( void *warg )
{
   int ME;

   ME = *((int *)warg);

   while (1) prodwork(ME);

   pthread_exit(NULL);
}

void initline ( char line[], int M )
{
   int i, l;

   l = 4 + 10 * M;
   for (i=0; i<l; ++i) line[i] = ' ';
   line[l] = '\0';
}

void addquit ( char line[], int ME )
{
   int i;

   i = 4 + 10 * ME;
   line[i] = 'Q';
   line[i+1] = 'u';
   line[i+2] = 'i';
   line[i+3] = 't';
}

void addwait ( char line[], int ME, int nextpart )
{
   int i;

   i = 4 + 10 * ME;
   line[i] = 'W';
   line[i+1] = 'a';
   line[i+2] = 'i';
   line[i+3] = 't';
   if (nextpart < 10) line[i+5] = '0' + nextpart;
   else {
      line[i+5] = '0' + nextpart / 10;
      line[i+6] = '0' + nextpart % 10;
   }
}

void adddone ( char line[], int ME, int nextpart )
{
   int i;

   i = 4 + 10 * ME;
   line[i] = 'P';
   line[i+1] = 'a';
   line[i+2] = 'r';
   line[i+3] = 't';
   if (nextpart < 10) line[i+5] = '0' + nextpart;
   else {
      line[i+5] = '0' + nextpart / 10;
      line[i+6] = '0' + nextpart % 10;
   }
}

void addalldone ( char line[], int ME )
{
   int i;

   i = 4 + 10 * ME;
   line[i] = 'A';
   line[i+1] = 'l';
   line[i+2] = 'l';
   line[i+4] = 'd';
   line[i+5] = 'o';
   line[i+6] = 'n';
   line[i+7] = 'e';
}

void addsignal ( char line[], int w )
{
   int i;

   i = 4 + 10 * w;
   line[i] = 'W';
   line[i+1] = 'a';
   line[i+2] = 'k';
   line[i+3] = 'e';
   line[i+5] = 'u';
   line[i+6] = 'p';
}

void prodwork ( int ME ) {
   int nextidx, nextpart, p, q, r, w, allprereq;
   char line[1024];

   pthread_barrier_wait(&bop);

   pthread_mutex_lock(&mtx);
   if (NEXT == QUIT) {
      initline(line,M);
      addquit(line, ME);
      pthread_mutex_unlock(&mtx);
      printf("%s\n", line);
      pthread_exit(NULL);
   }

   nextidx = 0; nextpart = WORKER[ME][0];
   pthread_mutex_unlock(&mtx);

   while (nextpart != -1) {
      initline(line,M);
      pthread_mutex_lock(&mtx);
      allprereq = 1;
      for (p=0; PREREQ[nextpart][p] != -1; ++p) {
         if (PSTAT[PREREQ[nextpart][p]] == PENDING) { allprereq = 0; break; }
      }
      if (!allprereq) {
         WSTAT[ME] = WAITING;
         WINFO[ME] = nextpart;
         addwait(line,ME,nextpart);
         printf("%s\n", line);
         pthread_cond_wait(cnd+ME,&mtx);
      }
      WSTAT[ME] = WORKING;
      WINFO[ME] = nextpart;
      adddone(line, ME, nextpart);
      PSTAT[nextpart] = DONE;
      p = 0; q = DEP[nextpart][p];
      while (q != -1) {
         if (PSTAT[q] == PENDING) {
            allprereq = 1;
            for (r=0; PREREQ[q][r] != -1; ++r) {
               if (PSTAT[PREREQ[q][r]] == PENDING) { allprereq = 0; break; }
            }
            if (allprereq) {
               w = WASSIGNED[q];
               if ( (WSTAT[w] == WAITING) && (WINFO[w] == q) ) {
                  addsignal(line, w);
                  pthread_cond_signal(cnd + w);
               }
            }
         }
         ++p; q = DEP[nextpart][p];
      }
      printf("%s\n", line);
      ++nextidx; nextpart = WORKER[ME][nextidx];
      pthread_mutex_unlock(&mtx);
   }
   pthread_mutex_lock(&mtx);
   initline(line, M);
   addalldone(line, ME);
   printf("%s\n", line);
   WSTAT[ME] = FINISHED;
   pthread_mutex_unlock(&mtx);
   pthread_barrier_wait(&eop);
}
