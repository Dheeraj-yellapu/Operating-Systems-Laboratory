void readfile ( char *fname, char which )
{
   int **dep, **prereq, *wassigned, **worker, *pidx, *widx, n, m, i, j, k, l;
   FILE *fp;

   fp = (FILE *)fopen(fname, "r");
   if (fp == NULL) {
      fprintf(stderr, "*** Unable to open file %s\n", fname);
      exit(1);
   }
   fscanf(fp, "%d%d", &n, &m);
   dep = (int **)malloc(n * sizeof(int *));
   prereq = (int **)malloc(n * sizeof(int *));
   wassigned = (int *)malloc(n * sizeof(int));
   worker = (int **)malloc(m * sizeof(int *));
   pidx = (int *)malloc(n * sizeof(int));
   widx = (int *)malloc(m * sizeof(int));
   for (i=0; i<n; ++i) {
      dep[i] = (int *)malloc(n * sizeof(int));
      prereq[i] = (int *)malloc(n * sizeof(int));
   }
   for (i=0; i<m; ++i)  {
      worker[i] = (int *)malloc((n + 1) * sizeof(int));
      widx[i] = 0;
   }
   for (i=0; i<n; ++i) {
      fscanf(fp, "%d", &j);
      fscanf(fp, "%d", wassigned + j);
      k = 0;
      while (1) {
         fscanf(fp, "%d", &l);
         if (l < 0) break;
         dep[j][k] = l;
         ++k;
      }
      dep[j][k] = -1;
      pidx[i] = 0;
   }
   for (i=0; i<n; ++i) {
      for (j=0; j<n; ++j) {
         k = dep[i][j];
         if (k == -1) break;
         prereq[k][pidx[k]] = i;
         ++(pidx[k]);
      }
      k = wassigned[i];
      worker[k][widx[k]] = i;
      ++(widx[k]);
   }
   for (i=0; i<n; ++i) prereq[i][pidx[i]] = -1;
   for (i=0; i<m; ++i) worker[i][widx[i]] = -1;
   free(pidx); free(widx);
   if (which == 'f') {
      fn = n;
      fm = m;
      fdep = dep;
      fprereq = prereq;
      fassigned = wassigned;
      fworker = worker;
      fpstat = (int *)malloc(n * sizeof(int));
      fwstat = (int *)malloc(m * sizeof(int));
      fwinfo = (int *)malloc(m * sizeof(int));
   } else if (which == 'b') {
      bn = n;
      bm = m;
      bdep = dep;
      bprereq = prereq;
      bassigned = wassigned;
      bworker = worker;
      bpstat = (int *)malloc(n * sizeof(int));
      bwstat = (int *)malloc(m * sizeof(int));
      bwinfo = (int *)malloc(m * sizeof(int));
   } else {
      fprintf(stderr, "*** Unable to recognize the car type\n");
      exit(2);
   }
}

void printinfo ( int n, int m, int **dep, int **prereq, int **worker)
{
   int i, j, k;

   printf("\n    Dependencies\n");
   for (i=0; i<n; ++i) {
      printf("    %2d ->", i);
      for (j=0; j<n; ++j) {
         k = dep[i][j];
         if (k == -1) break;
         printf(" %2d", k);
      }
      printf("\n");
   }

   printf("\n    Prerequisites\n");
   for (i=0; i<n; ++i) {
      printf("    %2d <-", i);
      for (j=0; j<n; ++j) {
         k = prereq[i][j];
         if (k == -1) break;
         printf(" %2d", k);
      }
      printf("\n");
   }

   printf("\n    Worker assignment\n");
   for (i=0; i<m; ++i) {
      printf("    %2d :", i);
      for (j=0; j<n; ++j) {
         k = worker[i][j];
         if (k == -1) break;
         printf(" %2d", k);
      }
      printf("\n");
   }
}

void nextprod ( char which )
{
   int p, w;

   if (which == 'f') {
      N = fn; M = fm; DEP = fdep; PREREQ = fprereq; WASSIGNED = fassigned;
      WORKER = fworker; PSTAT = fpstat; WSTAT = fwstat; WINFO = fwinfo;
      NEXT = FOO;
      printf("\n+++ Production of a foocar begins\n\n");
   } else if (which == 'b') {
      N = bn; M = bm; DEP = bdep; PREREQ = bprereq; WASSIGNED = bassigned;
      WORKER = bworker; PSTAT = bpstat; WSTAT = bwstat; WINFO = bwinfo;
      NEXT = BAR;
      printf("\n+++ Production of a barcar begins\n\n");
   } else if (which == 'q') {
      printf("\n+++ All productions completed\n\n");
      NEXT = QUIT;
   } else {
      fprintf(stderr, "*** Unknown car type...\n");
      exit(3);
   }
   pthread_mutex_lock(&mtx);
   for (p=0; p<N; ++p) PSTAT[p] = PENDING;
   for (w=0; w<M; ++w) WSTAT[w] = START;
   pthread_mutex_unlock(&mtx);
   printf("    ");
   for (w=0; w<M; ++w) {
      printf("WORKER %d ", w);
      if (w < 10)  printf(" ");
   }
   printf("\n");
   printf("    ");
   for (w=0; w<M; ++w) printf("--------  ");
   printf("\n");
   pthread_barrier_wait(&bop);
   if (which != 'q') pthread_barrier_wait(&eop);
}

void prodloop ( int f, int b )
{
   while ((f > 0) || (b > 0)) {
      if (f > 0) { nextprod('f'); --f; }
      if (b > 0) { nextprod('b'); --b; }
   }
   nextprod('q');
}

int main ( int argc, char *argv[] )
{
   char *foofname, *barfname;
   int f, b, w, MW, warg[MAXWORKER];
   pthread_t tid[MAXWORKER];

   f = (argc >= 2) ? atoi(argv[1]) : 4;
   b = (argc >= 3) ? atoi(argv[2]) : 2;
   foofname = (argc >= 4) ? argv[3] : strdup("fooschedule.txt");
   barfname = (argc >= 5) ? argv[4] : strdup("barschedule.txt");

   readfile(foofname, 'f');
   readfile(barfname, 'b');

   printf("\n+++ Foocar\n"); printinfo(fn, fm, fdep, fprereq, fworker);
   printf("\n+++ Barcar\n"); printinfo(bn, bm, bdep, bprereq, bworker);

   MW = (fm >= bm) ? fm : bm;
   if (MW > fm) {
      fworker = (int **)realloc(fworker, MW * sizeof(int *));
      for (w=fm; w<MW; ++w) {
         fworker[w] = (int *)malloc(sizeof(int));
         fworker[w][0] = -1;
      }
      fwstat = (int *)realloc(fwstat, MW * sizeof(int));
      fwinfo = (int *)realloc(fwinfo, MW * sizeof(int));
   }
   if (MW > bm) {
      bworker = (int **)realloc(bworker, MW * sizeof(int *));
      for (w=bm; w<MW; ++w) {
         bworker[w] = (int *)malloc(sizeof(int));
         bworker[w][0] = -1;
      }
      bwstat = (int *)realloc(bwstat, MW * sizeof(int));
      bwinfo = (int *)realloc(bwinfo, MW * sizeof(int));
   }
   fm = bm = MW;

   pthread_mutex_trylock(&mtx);
   pthread_mutex_unlock(&mtx);
   pthread_barrier_init(&bop, NULL, MW + 1);
   pthread_barrier_init(&eop, NULL, MW + 1);
   for (w=0; w<MW; ++w) cnd[w] = (pthread_cond_t)PTHREAD_COND_INITIALIZER;
   
   for (w=0; w<MW; ++w) {
      warg[w] = w;
      pthread_create(tid + w, NULL, wmain, (void *)(warg + w));
   }

   prodloop(f, b);

   for (w=0; w<MW; ++w) pthread_join(tid[w], NULL);

   exit(0);
}
