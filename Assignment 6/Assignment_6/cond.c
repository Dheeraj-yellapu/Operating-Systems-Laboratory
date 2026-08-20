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

#define MTX 0
#define CND 1

typedef struct cond_t
{
    int semids, shmid;
} cond_t;

void P(int semid, int semnum)
{
    struct sembuf b;
    b.sem_flg = 0;
    b.sem_num = semnum;
    b.sem_op = -1;
    semop(semid, &b, 1);
}

void V(int semid, int semnum)
{
    struct sembuf b;
    b.sem_flg = 0;
    b.sem_num = semnum;
    b.sem_op = 1;
    semop(semid, &b, 1);
}

cond_t cond_create(int token1, int token2)
{
    cond_t CV;
    CV.semids = semget(token1, 2, 0666 | IPC_CREAT | IPC_EXCL);
    CV.shmid = shmget(token2, sizeof(int), 0666 | IPC_CREAT | IPC_EXCL);
    return CV;
}

void cond_init(cond_t CV)
{
    semctl(CV.semids, MTX, SETVAL, 1);
    semctl(CV.semids, CND, SETVAL, 0);
    int *count = (int *)shmat(CV.shmid, NULL, 0);
    (*count) = 0;
    shmdt(count);
}

void cond_lock(cond_t CV)
{
    P(CV.semids, MTX);
}

void cond_unlock(cond_t CV)
{
    V(CV.semids, MTX);
}

// cond_lock(CV);  // USER
void cond_wait(cond_t CV)
{
    int *count = (int *)shmat(CV.shmid, NULL, 0);
    (*count)++;
    shmdt(count);
    cond_unlock(CV);
    // sleep(1);
    P(CV.semids, CND);
    cond_lock(CV);
    count = (int *)shmat(CV.shmid, NULL, 0);
    (*count)--;
    shmdt(count);
}
// cond_unlock(CV); // USER

// cond_lock(CV);  // USER
void cond_signal(cond_t CV)
{
    int *count = (int *)shmat(CV.shmid, NULL, 0);
    if ((*count) > 0)
    {
        V(CV.semids, CND);
        (*count)--;
    }
    shmdt(count);
}
// cond_unlock(CV); // USER

// cond_lock(CV);  // USER
void cond_broadcast(cond_t CV)
{
    int *count = (int *)shmat(CV.shmid, NULL, 0);
    if ((*count) > 0)
    {
        struct sembuf b;
        b.sem_flg = 0;
        b.sem_num = CND;
        b.sem_op = (*count);
        semop(CV.semids, &b, 1);
    }
    shmdt(count);
}
// cond_unlock(CV); // USER

void cond_destroy(cond_t CV)
{
    shmctl(CV.shmid, IPC_RMID, NULL);

    semctl(CV.semids, 0, IPC_RMID, 0);
    semctl(CV.semids, 1, IPC_RMID, 0);
}