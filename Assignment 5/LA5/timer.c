#include "common.c"

int main ( )
{
   int p, i, nrunning;

   signal(SIGINT, terminate);
   join_resources();
   timerpid = getpid();
   P(SYNCsem);
   V(SYNCsem);
   P(Tsem);
   V(Tsem);
   while (1) {
      usleep(SCALE_FACTOR + SHORT_DELAY);
      P(PCBsem);
      nrunning = 0;
      for (i=0; i<nproc; ++i) if (PCB[i].state == RUNNING) ++nrunning;
      if (nrunning > 1) printf("How come %d processes are running together???\n", nrunning);
      V(PCBsem);
      P(Tsem);
      ++time;
      V(Tsem);
      P(SYNCsem);
      usleep(SHORT_DELAY);
      V(SYNCsem);

      P(Tsem);
      p = running;
      P(PCBsem);
      if ( (p != NOPROC) && (int_time == time) && (PCB[p].state == RUNNING) )
         kill(PCB[p].pid, SIGUSR1);
      V(PCBsem);
      V(Tsem);
   }
   leave_resources();
   exit(0);
}
