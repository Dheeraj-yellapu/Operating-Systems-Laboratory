#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h> 
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h> 
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>

typedef struct {
   int shmid;
   int semid;
} barrier_t;

barrier_t barrier_create ( int shmkey, int semkey )
{
   barrier_t B;

   B.shmid = shmget(shmkey, sizeof(int) * 2, 0666 | IPC_CREAT);
   B.semid = semget(semkey, 3, 0666 | IPC_CREAT);
   return B;
}

void barrier_destroy ( barrier_t B )
{
   shmctl(B.shmid, IPC_RMID, NULL);
   semctl(B.semid, 0, IPC_RMID);
}

void barrier_init ( barrier_t B, int m )
{
   int *M;

   M = (int *)shmat(B.shmid, NULL, 0);
   M[0] = m; M[1] = 0;
   shmdt(M);

   semctl(B.semid, 0, SETVAL, 1);
   semctl(B.semid, 1, SETVAL, 0);
   semctl(B.semid, 2, SETVAL, 0);
}

void barrier_join ( barrier_t B )
{
   int *M, i;
   struct sembuf Pbuf, Vbuf;

   Pbuf.sem_num = 0; Pbuf.sem_op = -1; Pbuf.sem_flg = 0;
   Vbuf.sem_num = 0; Vbuf.sem_op = 1; Vbuf.sem_flg = 0;

   semop(B.semid, &Pbuf, 1);
   M = (int *)shmat(B.shmid, NULL, 0);
   ++M[1];
   if (M[1] < M[0]) {
      semop(B.semid, &Vbuf, 1);
      Pbuf.sem_num = 1;
      semop(B.semid, &Pbuf, 1);
      Vbuf.sem_num = 2;
      semop(B.semid, &Vbuf, 1);
   } else if (M[1] == M[0]) {
      for (i=1; i<M[0]; ++i) {
         Vbuf.sem_num = 1;
         Pbuf.sem_num = 2;
         semop(B.semid, &Vbuf, 1);
         semop(B.semid, &Pbuf, 1);
      }
      M[1] = 0;
      Vbuf.sem_num = 0;
      semop(B.semid, &Vbuf, 1);
   } else {
      fprintf(stderr, "*** This situation is not possible\n");
      semop(B.semid, &Vbuf, 1);
   }

   shmdt(M);
}
