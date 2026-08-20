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
} cond_t;

cond_t cond_create ( key_t shmkey, key_t semkey )
{
   cond_t C;

   C.shmid = shmget(shmkey, sizeof(int), 0666 | IPC_CREAT);
   C.semid = semget(semkey, 2, 0666 | IPC_CREAT);
   return C;
}

void cond_destroy ( cond_t C )
{
   shmctl(C.shmid, IPC_RMID, NULL);
   semctl(C.semid, 0, IPC_RMID);
}

void cond_init ( cond_t C )
{
   int *nwait;

   nwait = (int *)shmat(C.shmid, NULL, 0);
   *nwait = 0;
   shmdt(nwait);
   semctl(C.semid, 0, SETVAL, 1);
   semctl(C.semid, 1, SETVAL, 0);
}

void cond_lock ( cond_t C )
{
   struct sembuf b;

   b.sem_num = 0;
   b.sem_flg = 0;
   b.sem_op = -1;
   semop(C.semid, &b, 1);
}

void cond_unlock ( cond_t C )
{
   struct sembuf b;
   
   b.sem_num = 0;
   b.sem_flg = 0;
   b.sem_op = 1;
   semop(C.semid, &b, 1);
}

void cond_wait ( cond_t C )
{
   struct sembuf b;
   int *nwait;

   b.sem_num = 1; b.sem_flg = 0; b.sem_op = -1;
   nwait = (int *)shmat(C.shmid, NULL, 0);

   ++(*nwait);
   cond_unlock(C);

   sleep(1);
   semop(C.semid, &b, 1);

   cond_lock(C);
   --(*nwait);

   shmdt(nwait);
}

/* void cond_wait ( cond_t C )
{
   struct sembuf b[2];
   int *nwait;

   nwait = (int *)shmat(C.shmid, NULL, 0);
   ++(*nwait);

   b[0].sem_num = 0; b[0].sem_flg = 0; b[0].sem_op = 1;
   b[1].sem_num = 1; b[1].sem_flg = 0; b[1].sem_op = -1;
   semop(C.semid, b, 2);

   cond_lock(C);
   --(*nwait);

   shmdt(nwait);
} */

void cond_signal ( cond_t C )
{
   struct sembuf b;
   int *nwait;

   nwait = (int *)shmat(C.shmid, NULL, 0);

   if (*nwait > 0) {
      b.sem_num = 1; b.sem_flg = 0; b.sem_op = 1;
      semop(C.semid, &b, 1);
   }

   shmdt(nwait);
}

void cond_broadcast ( cond_t C )
{
   struct sembuf b;
   int *nwait;

   nwait = (int *)shmat(C.shmid, NULL, 0);

   if (*nwait > 0) {
      b.sem_num = 1; b.sem_flg = 0; b.sem_op = *nwait;
      semop(C.semid, &b, 1);
   }

   shmdt(nwait);
}
