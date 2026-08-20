#include "useful.h"

// IPC handles
static int semid = -1, shmid_t = -1, shmid_pcb = -1;
static Tmem *ts = nullptr;
static PCBmem *pcb = nullptr;

void sigint_handler(int) {
    shmdt(ts);
    shmdt(pcb);
    cout << "[Timer] Exiting.\n";
    exit(0);
}

int main() {
    signal(SIGINT, sigint_handler);

    semid = getSemID();
    ts = initT(shmid_t);
    pcb = initPCB(shmid_pcb);

    P(semid, SEM_T);
    ts->timer_pid = getpid();
    V(semid, SEM_T);

    cout << "[Timer] PID=" << getpid() << ". \n";

    // Wait for process 0
    P(semid, SEM_SYNC);

    P(semid, SEM_T);
    ts->global_t = 0;
    V(semid, SEM_T);
    V(semid, SEM_SYNC); // now SYNC=1, loop begins

    while (true) {
        usleep(DELTA_US + DELTA2_US);
        P(semid, SEM_T);
        ts->global_t++;
        int t = ts->global_t;
        int nxt = ts->next_interrupt;
        int run = ts->running_serial;
        V(semid, SEM_T);
        // cout << t << ' ' << run << ' ' << nxt << '\n';
        // Send SIGUSR1 if quantum expired
        if (run >= 0 && nxt >= 0 && t == nxt) {
            P(semid, SEM_PCB);
            int pid = (run < MAX_PROC) ? pcb[run].pid : -1;
            V(semid, SEM_PCB);
            // cout << nxt << "----\n"; 
            if (pid > 0) kill(pid, SIGUSR1);
        }
        // Small delta
        P(semid, SEM_SYNC);
        usleep(DELTA2_US);
        V(semid, SEM_SYNC);
    }
}