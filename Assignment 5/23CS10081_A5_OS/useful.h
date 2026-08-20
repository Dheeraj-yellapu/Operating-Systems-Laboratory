#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <sys/wait.h>
#include <signal.h>
#include <unistd.h>
#include <bits/stdc++.h>

using namespace std;

#define DELTA_US 50000
#define DELTA2_US 20000

#define QUANTUM_P0 10
#define QUANTUM_P1 5
#define QUANTUM_P2 2

#define STATE_READY 0
#define STATE_RUNNING 1
#define STATE_IO 2
#define STATE_EXITED 3

#define MAX_PROC 500 // Change if needed
#define RQ_S (MAX_PROC + 1)
#define RQ_TOTAL (RQ_S + 3)

// IPC keys
#define KEY_RQ 0xABCD1
#define KEY_PCB 0xABCD2
#define KEY_T 0xABCD3
#define KEY_SEM 0xABCE1

// Semaphore indices
#define SEM_RQ 0
#define SEM_PCB 1
#define SEM_T 2
#define SEM_SYNC 3

// Shared
struct PCBmem {
    int serial, pid, priority, state;
};
struct Tmem {
    int global_t;
    int running_serial;
    int next_interrupt;
    int manager_pid;
    int timer_pid;
};

void P(int semid, int n) {
    struct sembuf b;
    b.sem_num = n;
    b.sem_op = -1;
    b.sem_flg = 0;
    while (semop(semid, &b, 1) == -1 && errno == EINTR)
    {
    }
}

void V(int semid, int n) {
    struct sembuf b;
    b.sem_num = n;
    b.sem_op = 1;
    b.sem_flg = 0;
    while (semop(semid, &b, 1) == -1 && errno == EINTR)
    {
    }
}

void waittillzero(int semid, int n) {
    struct sembuf b = {(unsigned short)n, 0, 0};
    while (semop(semid, &b, 1) == -1 && errno == EINTR)
    {
    }
}

int *initRQ(int &shmid) {
    shmid = shmget(KEY_RQ, RQ_TOTAL * sizeof(int), 0666);
    int *p = (int *)shmat(shmid, NULL, 0);
    return p;
}

PCBmem *initPCB(int &shmid) {
    shmid = shmget(KEY_PCB, MAX_PROC * sizeof(PCBmem), 0666);
    PCBmem *p = (PCBmem *)shmat(shmid, NULL, 0);
    return p;
}

Tmem *initT(int &shmid) {
    shmid = shmget(KEY_T, sizeof(Tmem), 0666);
    Tmem *p = (Tmem *)shmat(shmid, NULL, 0);
    return p;
}

int getSemID() {
    int s = semget(KEY_SEM, 4, 0666);
    return s;
}