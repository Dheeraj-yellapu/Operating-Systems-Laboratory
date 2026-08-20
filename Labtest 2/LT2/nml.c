#include "barrier.c"

barrier_t B;

void bloop ( int myid, int m, int l, int shmid, int semid )
{
   int t, *J, endloop, mycount = 0;
   struct sembuf b;

   J = (int *)shmat(shmid, NULL, 0);
   b.sem_num = 0; b.sem_flg = 0;

   t = m * l; endloop = 0;
   while (1) {
      b.sem_op = -1;
      semop(semid, &b, 1);
      if (*J == t) endloop = 1; else ++(*J);
      b.sem_op = 1;
      semop(semid, &b, 1);
      if (endloop) break;
      printf("+++ Process %d is going to join barrier\n", myid);
      ++mycount;
      barrier_join(B);
      printf("\t\t+++ Process %d has left barrier\n", myid);
   }

   shmdt(J);

   printf("\t+++ Process %d took part in %d lifts\n", myid, mycount);

   exit(0);
}

int main ( int argc, char *argv[] )
{
   int n = 7, m = 5, l = 3, i;
   int shmid, semid, *J;

   if (argc > 1) n = atoi(argv[1]);
   if (argc > 2) m = atoi(argv[2]);
   if (argc > 3) l = atoi(argv[3]);

   B = barrier_create(IPC_PRIVATE, IPC_PRIVATE);
   barrier_init(B, m);

   shmid = shmget(IPC_PRIVATE, sizeof(int), 0666 | IPC_CREAT);
   J = (int *)shmat(shmid, NULL, 0);
   *J = 0;
   shmdt(J);

   semid = semget(IPC_PRIVATE, 1, 0666 | IPC_CREAT);
   semctl(semid, 0, SETVAL, 1);

   for (i=1; i<=n; ++i) {
      if (!fork()) bloop(i,m,l,shmid,semid);
   }

   for (i=0; i<n; ++i) wait(NULL);

   barrier_destroy(B);
   shmctl(shmid, IPC_RMID, NULL);
   semctl(semid, 0, IPC_RMID);

   exit(0);
}
