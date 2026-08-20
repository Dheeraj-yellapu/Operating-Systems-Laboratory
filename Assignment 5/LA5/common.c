#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>

#define MAXPROC 1000
#define RQSIZE (MAXPROC + 1)

#define EXITED 0
#define READY 1
#define RUNNING 2
#define IO 3

typedef struct {
   int sno;
   int priority;
   int pid;
   int state;
} pcbent;

#define front (RQ[RQSIZE])
#define back (RQ[RQSIZE+1])

/* Keys for shared-memory segments */
#define PCBshmkey ftok("/home", 1)
#define RQshmkey ftok("/home", 2)
#define Tshmkey ftok("/home", 3)

/* Sizeof of shared-memory segments */
#define PCBsize (MAXPROC * sizeof(pcbent))
#define RQsize ((RQSIZE + 2) * sizeof(int))
#define Tsize (6 * sizeof(int))

#define NOPROC -1
#define time (T[0])
#define running (T[1])
#define int_time (T[2])
#define timerpid (T[3])
#define managerpid (T[4])
#define nproc (T[5])

/* Keys for semaphores */
#define PCBsemkey ftok("/home", 11)
#define RQsemkey ftok("/home", 12)
#define Tsemkey ftok("/home", 13)
#define SYNCsemkey ftok("/home", 14)

/* Timing-related definitions */
#define SCALE_FACTOR 50000
#define SHORT_DELAY 10000

/* Scheduler-related definitions */
#define SCHED_ON_ARRIVAL -1
#define SCHED_ON_CPU_COMPLETION -2
#define SCHED_ON_IO_COMPLETION -3
#define SCHED_ON_EXIT -4
#define SCHED_ON_TIMEOUT SIGUSR1

int PCBshm, RQshm, Tshm, PCBsem, RQsem, Tsem, SYNCsem;
pcbent *PCB;
int *RQ;
int *T;
int mytime;
int quantum[3] = {10, 5, 2};

void create_resources ( )
{
   PCBshm = shmget(PCBshmkey, PCBsize, 0666 | IPC_CREAT | IPC_EXCL);
   RQshm = shmget(RQshmkey, RQsize, 0666 | IPC_CREAT | IPC_EXCL);
   Tshm = shmget(Tshmkey, Tsize, 0666 | IPC_CREAT | IPC_EXCL);
   PCB = shmat(PCBshm, NULL, 0);
   RQ = shmat(RQshm, NULL, 0);
   T = shmat(Tshm, NULL, 0);
   time = 0;
   running = NOPROC;
   int_time = -1;
   front = 0;
   back = RQSIZE - 1;
   nproc = 0;

   PCBsem = semget(PCBsemkey, 1, 0666 | IPC_CREAT | IPC_EXCL);
   RQsem = semget(RQsemkey, 1, 0666 | IPC_CREAT | IPC_EXCL);
   Tsem = semget(Tsemkey, 1, 0666 | IPC_CREAT | IPC_EXCL);
   SYNCsem = semget(SYNCsemkey, 1, 0666 | IPC_CREAT | IPC_EXCL);

   semctl(PCBsem, 0, SETVAL, 1);
   semctl(RQsem, 0, SETVAL, 1);
   semctl(Tsem, 0, SETVAL, 1);
   semctl(SYNCsem, 0, SETVAL, 0);
}

void join_resources ( )
{
   PCBshm = shmget(PCBshmkey, PCBsize, 0666);
   RQshm = shmget(RQshmkey, RQsize, 0666);
   Tshm = shmget(Tshmkey, Tsize, 0666);
   PCB = shmat(PCBshm, NULL, 0);
   RQ = shmat(RQshm, NULL, 0);
   T = shmat(Tshm, NULL, 0);

   PCBsem = semget(PCBsemkey, 1, 0666);
   RQsem = semget(RQsemkey, 1, 0666);
   Tsem = semget(Tsemkey, 1, 0666);
   SYNCsem = semget(SYNCsemkey, 1, 0666);
}

void leave_resources ( )
{
   shmdt(PCB);
   shmdt(RQ);
   shmdt(T);
}

void remove_resources ( )
{
   shmctl(PCBshm, IPC_RMID, NULL);
   shmctl(RQshm, IPC_RMID, NULL);
   shmctl(Tshm, IPC_RMID, NULL);

   semctl(PCBsem, 0, IPC_RMID);
   semctl(RQsem, 0, IPC_RMID);
   semctl(Tsem, 0, IPC_RMID);
   semctl(SYNCsem, 0, IPC_RMID);
}

void P ( int s )
{
   struct sembuf b;

   b.sem_num = 0;
   b.sem_flg = 0;
   b.sem_op = -1;
   semop(s, &b, 1);
}

void V ( int s )
{
   struct sembuf b;

   b.sem_num = 0;
   b.sem_flg = 0;
   b.sem_op = 1;
   semop(s, &b, 1);
}

void W ( int s )
{
   struct sembuf b;

   b.sem_num = 0;
   b.sem_flg = 0;
   b.sem_op = 0;
   semop(s, &b, 1);
}

int emptyqueue ( )
{
   return (front == (back + 1) % RQSIZE);
}

int fullqueue ( )
{
   return (front == (back + 2) % RQSIZE);
}

void enqueue ( int p )
{
   P(RQsem);
   back = (back + 1) % RQSIZE;
   RQ[back] = p;
   V(RQsem);
}

int get_front ( )
{
   int p;

   P(RQsem);
   if (emptyqueue()) p = NOPROC;
   else p = RQ[front];
   V(RQsem);
   return p;
}

void dequeue ( )
{
   P(RQsem);
   if (!emptyqueue()) front = (front + 1) % RQSIZE;
   V(RQsem);
}

void printq ( )
{
   int i;

   P(RQsem);
   printf("Ready queue = (");
   if (!emptyqueue()) {
      i = front;
      while (1) {
         printf(" %d", RQ[i]);
         if (i == back) break;
         i = (i + 1) % RQSIZE;
      }
   }
   V(RQsem);
   printf(" )\n");
}

void waituntilnow ( int p )
{
   P(Tsem);
   if ( (p >= 0) && (mytime == time) ) {
      fprintf(stderr, "\t\t*** [Process %d] Out of sync (%d)???\n", p, mytime);
      V(Tsem); return;
   }
   if (mytime > time + 1) {
      if (p < 0)
         fprintf(stderr, "\t\t*** [Launcher] Why am I in future (%d)???\n", mytime);
      else
         fprintf(stderr, "\t\t*** [Process %d] Why am I in future (%d)???\n", p, mytime);
   } else if (mytime < time) {
      if (p < 0)
         fprintf(stderr, "\t\t*** [Launcher] Why am I so back in past (%d)???\n", mytime);
      else 
         fprintf(stderr, "\t\t*** [Process %d] Why am I so back in past (%d)???\n", p, mytime);
   } else if (mytime == time + 1) {
      V(Tsem);
      W(SYNCsem);
      P(Tsem);
   }
   mytime = time;
   // printf("\t\t\t\t\t\tTsem = %d\n", semctl(Tsem, 0, GETVAL));
   V(Tsem);
   // printf("[Process %d] Sync done at time = %d\n", p, mytime);
}

void terminate ( int sig )
{
   leave_resources();
   exit(0);
}

void full_terminate ( int sig )
{
   remove_resources();
   exit(0);
}
