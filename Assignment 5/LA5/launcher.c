#include "common.c"

int pid1, pid2;

int launchall ( )
{
   char *argv[26];
   int p = 0, i, ltime, priority, cpub, iob;
   FILE *fp;

   argv[0] = strdup("./process");
   for (i=1; i<25; ++i) argv[i] = (char *)malloc(16 * sizeof(char));
   argv[25] = NULL;
   fp = fopen("bursts.txt", "r");
   while (1) {
      fscanf(fp, "%d", &ltime);
      if (ltime < 0) break;
      sprintf(argv[1], "%d", p);
      fscanf(fp, "%d", &priority);
      sprintf(argv[2], "%d", priority);
      sprintf(argv[3], "%d", ltime);
      for (i=0; i<10; ++i) {
         fscanf(fp, "%d%d", &cpub, &iob);
         sprintf(argv[4+2*i], "%d", cpub);
         sprintf(argv[5+2*i], "%d", iob);
      }
      fscanf(fp, "%d", &cpub);
      sprintf(argv[24], "%d", cpub);
      waituntilnow(-1);
      while (mytime < ltime) {
         usleep(SCALE_FACTOR);
         ++mytime;
         waituntilnow(-1);
      }
      if (!fork()) execvp("process", argv);
      P(Tsem);
      nproc = ++p;
      V(Tsem);
   }
   fclose(fp);
   return p;
}

void waitall ( int n )
{
   int i;

   for (i=0; i<n; ++i) wait(NULL);
   printf("\t\t\t[Launcher] All processes exited\n");
   fflush(stdout);
}

void kill_and_terminate ( int sig )
{
   kill(pid1,SIGINT);
   kill(pid2,SIGINT);
   terminate(SIGINT);
}

int main ( )
{
   int n;

   signal(SIGINT, kill_and_terminate);
   join_resources();
   pid1 = timerpid;
   pid2 = managerpid;
   mytime = 0;
   printf("[%d] Launcher Ready\n", mytime);
   fflush(stdout);
   n = launchall();
   waitall(n);
   leave_resources();
   kill(pid1,SIGINT);
   kill(pid2,SIGINT);
   exit(0);
}
