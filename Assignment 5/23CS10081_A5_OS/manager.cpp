#include "useful.h"

static int shmid_rq = -1, shmid_pcb = -1, shmid_t = -1, semid = -1;

void sigclear(int) {
    shmctl(shmid_rq, IPC_RMID, NULL);
    shmctl(shmid_pcb, IPC_RMID, NULL);
    shmctl(shmid_t, IPC_RMID, NULL);
    semctl(semid, 0, IPC_RMID);
    cout << "[Manager] IPC removed. Exiting.\n";
    exit(0);
}

int main() {
    shmid_rq = shmget(KEY_RQ, RQ_TOTAL * sizeof(int), IPC_CREAT | 0666);
    shmid_pcb = shmget(KEY_PCB, MAX_PROC * sizeof(PCBmem), IPC_CREAT | 0666);
    shmid_t = shmget(KEY_T, sizeof(Tmem), IPC_CREAT | 0666);

    int *rq = (int *)shmat(shmid_rq, NULL, 0);
    memset(rq, 0, RQ_TOTAL * sizeof(int));
    shmdt(rq);

    PCBmem *pcb = (PCBmem *)shmat(shmid_pcb, NULL, 0);
    for (int i = 0; i < MAX_PROC; i++)
    {
        pcb[i] = {i, -1, -1, STATE_EXITED};
    }
    shmdt(pcb);

    Tmem *ts = (Tmem *)shmat(shmid_t, NULL, 0);
    ts->global_t = 0;
    ts->running_serial = -1;
    ts->next_interrupt = -1;
    ts->manager_pid = getpid();
    ts->timer_pid = -1;
    shmdt(ts);

    semid = semget(KEY_SEM, 4, IPC_CREAT | 0666);
    // RQ=1, PCB=1, T=1, SYNC=0
    unsigned short iv[4] = {1, 1, 1, 0};
    semctl(semid, 0, SETALL, iv);

    printf("[Manager] PID=%d. IPC created.\n", getpid());
    signal(SIGINT, sigclear);
    pause();
    sigclear(0);
}