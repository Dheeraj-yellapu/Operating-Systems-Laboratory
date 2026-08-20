#include "common.c"

int proc_no, priority;
int CPU_BURST[11], IO_BURST[10];
int burstno;

void schedule_next ( int sig )
{
   int front_p;

   P(Tsem);
   if (sig == SCHED_ON_TIMEOUT) {
      printf("[%d] Process %d: Interrupted\n", mytime, proc_no); fflush(stdout);
      fflush(stdout);
      enqueue(proc_no);
      if (running == proc_no) {
         running = NOPROC;
         int_time = -1;
      }
   }

   if ( (running == NOPROC) && (get_front() == NOPROC) ) {
      running = NOPROC;
      int_time = -1;
      printf("\t[%d] Process %d: CPU goes idle\n", mytime, proc_no); fflush(stdout);
      fflush(stdout);
      V(Tsem);
      return;
   }

   if (sig == SCHED_ON_TIMEOUT) {
      front_p = get_front();
      dequeue();
      P(PCBsem);
      PCB[proc_no].state = READY;
      PCB[front_p].state = RUNNING;
      int_time = mytime + quantum[PCB[front_p].priority];
      running = front_p;
      V(PCBsem);
      printf("[%d] Process %d: Context switch to process %d with next interrupt time = %d\n", mytime, proc_no, front_p, int_time);
      fflush(stdout);
      V(Tsem);
      return;
   }

   if (running != NOPROC) {
      V(Tsem);
      return;
   }

   front_p = get_front();
   dequeue();
   P(PCBsem);
   PCB[front_p].state = RUNNING;
   int_time = mytime + quantum[PCB[front_p].priority];
   running = front_p;
   printf("[%d] Process %d: Going from READY to RUNNING with next interrupt time = %d\n", mytime, front_p, int_time);
   fflush(stdout);
   V(PCBsem);
   V(Tsem);
}

void do_bursts ( )
{
   int oldstate, mystate;
   // waituntilnow(proc_no);
   while (1) {
      usleep(SCALE_FACTOR / 2);
      P(PCBsem);
      oldstate = PCB[proc_no].state;
      V(PCBsem);
      usleep(SCALE_FACTOR / 2);
      ++mytime;
      waituntilnow(proc_no);
      P(PCBsem);
      mystate = PCB[proc_no].state;
      V(PCBsem);
      if (mystate == RUNNING) {
         if (oldstate == RUNNING) --CPU_BURST[burstno];
         if (CPU_BURST[burstno] == 0) {
            printf("[%d] Process %d: CPU burst %d complete\n", mytime, proc_no, burstno);
            fflush(stdout);
            P(Tsem);
            if (running == proc_no) {
               int_time = -1;
               running = NOPROC;
            }
            V(Tsem);
            schedule_next(SCHED_ON_CPU_COMPLETION); /* voluntary context switch */
            if (burstno == 10) {
               printf("\t\t\t\t\t[%d] Process %d: Exiting\n", mytime, proc_no);
               fflush(stdout);
               P(PCBsem);
               PCB[proc_no].state = EXITED;
               V(PCBsem);
               return;
            }
            P(PCBsem);
            PCB[proc_no].state = IO;
            V(PCBsem);
            while (IO_BURST[burstno] > 0) {  /* IO burst */
               usleep(SCALE_FACTOR);
               ++mytime;
               waituntilnow(proc_no);
               --IO_BURST[burstno];
            }
            printf("[%d] Process %d: IO burst %d complete\n", mytime, proc_no, burstno);
            fflush(stdout);
            enqueue(proc_no);
            P(PCBsem);
            PCB[proc_no].state = READY;
            V(PCBsem);
            ++burstno;
            schedule_next(SCHED_ON_IO_COMPLETION);
         }
      }
   }
}

int main ( int argc, char *argv[] )
{
   int i;
   proc_no = atoi(argv[1]);
   priority = atoi(argv[2]);
   mytime = atoi(argv[3]);
   for (i=0; i<10; ++i) {
      CPU_BURST[i] = atoi(argv[4+2*i]);
      IO_BURST[i] = atoi(argv[5+2*i]);
   }
   CPU_BURST[10] = atoi(argv[24]);
   burstno = 0;
   join_resources();
   signal(SIGUSR1, schedule_next);  /* involuntary context switch */
   signal(SIGINT, terminate);
   printf("[%d] Process %d: Arrival with priority = %d\n", mytime, proc_no, priority);
   fflush(stdout);
   P(Tsem); enqueue(proc_no);
   if (proc_no == 0) V(SYNCsem);
   P(PCBsem);
   PCB[proc_no].sno = proc_no;
   PCB[proc_no].priority = priority;
   PCB[proc_no].pid = getpid();
   PCB[proc_no].state = READY;
   V(PCBsem);
   V(Tsem);
   schedule_next(SCHED_ON_ARRIVAL);
   do_bursts();
   leave_resources();
   exit(0);
}
