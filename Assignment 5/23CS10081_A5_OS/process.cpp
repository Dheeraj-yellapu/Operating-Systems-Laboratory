#include "useful.h"

// Queue handling
bool rqEmpty(int *rq) {
    return rq[RQ_S + 1] == rq[RQ_S + 2];
}

bool rqFull(int *rq) {
    return (rq[RQ_S + 2] + 1) % (RQ_S + 1) == rq[RQ_S + 1];
}

void rqPush(int *rq, int v) {
    rq[rq[RQ_S + 2]] = v;
    rq[RQ_S + 2] = (rq[RQ_S + 2] + 1) % (RQ_S + 1);
}

int rqPop(int *rq) {
    if (rqEmpty(rq))  return -1;
    int v = rq[rq[RQ_S + 1]];
    rq[RQ_S + 1] = (rq[RQ_S + 1] + 1) % (RQ_S + 1);
    return v;
}

// IPC handles
static int semid = -1, shmid_rq = -1, shmid_pcb = -1, shmid_t = -1;
static int *rq = nullptr;
static PCBmem *pcb = nullptr;
static Tmem *ts = nullptr;
static int my_serial = -1, my_priority = 0;
static int cpu_burst[11], io_burst[10];
static volatile sig_atomic_t int_flag = 0;

static void sigusr1_handler(int) {
    // Raise a flag
    int_flag = 1;
}

static int q_of(int prior_p) {
    if (prior_p == 0) return QUANTUM_P0;
    if (prior_p == 1) return QUANTUM_P1;
    return QUANTUM_P2;
}

static int gtime() {
    P(semid, SEM_T);
    int t = ts->global_t;
    V(semid, SEM_T);
    return t;
}

// Sync local time
static int sync_time() {
    usleep(DELTA_US);
    waittillzero(semid, SEM_SYNC);
    return gtime();
}

// dispatch next process from RQ
static int dispatch_from_rq(int t, bool from_idle)
{
    if (rqEmpty(rq)) return -1;

    int ns = rqPop(rq);
    P(semid, SEM_PCB);
    int prior_p = pcb[ns].priority;
    pcb[ns].state = STATE_RUNNING;
    V(semid, SEM_PCB);

    int q = q_of(prior_p);

    P(semid, SEM_T);
    ts->running_serial = ns;
    // cout << ns << ' ' << q << '\n';
    ts->next_interrupt = t + q;
    V(semid, SEM_T);

    if (from_idle) {
        cout << "[" << t << "] Process " << ns << ": Going from READY to RUNNING with next interrupt time = " << (t + q) << "\n";
        cout.flush();
    }
    return ns;
}

// schedule_next
// mode 0: arrival/IO-complete- enqueue self, dispatch if CPU idle
// mode 1: CPU burst done- free CPU, dispatch next or go idle
// mode 2: timer interrupt- enqueue self, dispatch next, print context switch
static void schedule_next(int mode, int t) {
    P(semid, SEM_RQ);

    if (mode == 0) {
        rqPush(rq, my_serial);

        P(semid, SEM_PCB);
        pcb[my_serial].state = STATE_READY;
        V(semid, SEM_PCB);

        P(semid, SEM_T);
        int run = ts->running_serial;
        // cout << run << ' ';
        V(semid, SEM_T);
        if (run == -1) dispatch_from_rq(t, true);
        V(semid, SEM_RQ);
    }
    else if (mode == 1) {
        P(semid, SEM_T);
        ts->running_serial = -1;
        ts->next_interrupt = -1;
        V(semid, SEM_T);

        if (!rqEmpty(rq)) dispatch_from_rq(t, true);
        else {
            cout << "[" << t << "] CPU goes idle\n";
            cout.flush();
        }
        V(semid, SEM_RQ);
    } else {
        rqPush(rq, my_serial);

        P(semid, SEM_PCB);
        pcb[my_serial].state = STATE_READY;
        V(semid, SEM_PCB);

        P(semid, SEM_T);
        ts->running_serial = -1;
        ts->next_interrupt = -1;
        V(semid, SEM_T);

        int ns = dispatch_from_rq(t, false);
        int nq = 0;
        if (ns >= 0) {
            P(semid, SEM_PCB);
            nq = q_of(pcb[ns].priority);
            V(semid, SEM_PCB);
        }

        cout << "[" << t << "] Process " << my_serial << ": Context switch to process " << ns << " with next interrupt time = " << (t + nq) << "\n";
        cout.flush();

        V(semid, SEM_RQ);
    }
}

// wait_for_cpu
static int wait_for_cpu(int tau) {
    int wait_direct = DELTA2_US * 9 / 10;
    int wait_for_time = 1000;

    for (int elapsed = 0; elapsed < wait_direct; elapsed += wait_for_time) {
        P(semid, SEM_T);
        int r = ts->running_serial;
        // cout << r << ' ';
        V(semid, SEM_T);

        if (r == my_serial) return tau;
        usleep(wait_for_time);
    }
    while (true) {
        tau = sync_time();
        int_flag = 0;

        int wait_direct = DELTA2_US * 9 / 10;
        int wait_for_time = 1000;

        for (int elapsed = 0; elapsed < wait_direct; elapsed += wait_for_time)
        {
            P(semid, SEM_T);
            int r = ts->running_serial;
            V(semid, SEM_T);

            if (r == my_serial) return tau;
            usleep(wait_for_time);
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc < 25) {
        fprintf(stderr, "process: bad args\n");
        exit(1);
    }

    my_serial = atoi(argv[1]);
    int arrival = atoi(argv[2]);
    my_priority = atoi(argv[3]);

    for (int i = 0; i < 11; i++) {
        cpu_burst[i] = atoi(argv[4 + 2 * i]);
    }
    for (int i = 0; i < 10; i++) {
        io_burst[i] = atoi(argv[5 + 2 * i]);
    }

    (void)arrival;
    // cout << arrival << ' ';

    semid = getSemID();
    rq = initRQ(shmid_rq);
    pcb = initPCB(shmid_pcb);
    ts = initT(shmid_t);

    // Initialize PCB entry
    P(semid, SEM_PCB);
    pcb[my_serial] = {my_serial, getpid(), my_priority, STATE_READY};
    V(semid, SEM_PCB);

    signal(SIGUSR1, sigusr1_handler);

    // Process 0 starts
    if (my_serial == 0) V(semid, SEM_SYNC);
    int tau = gtime();

    cout << "[" << tau << "] Process " << my_serial << ": Arrival with priority = " << my_priority << "\n";
    cout.flush();
    schedule_next(0, tau);

    for (int burst_no = 0; burst_no <= 10; burst_no++) {
        tau = wait_for_cpu(tau);
        int rem = cpu_burst[burst_no];

        while (rem > 0) {
            tau = sync_time();
            rem--;
            if (int_flag) {
                int_flag = 0;
                if (rem > 0) {
                    cout << "[" << tau << "] Process " << my_serial << ": Interrupted\n";
                    cout.flush();
                    schedule_next(2, tau);
                    tau = wait_for_cpu(tau);
                }
            }
        }

        cout << "[" << tau << "] Process " << my_serial << ": CPU burst " << burst_no << " complete\n";
        cout.flush();

        // Exit after last CPU burst
        if (burst_no == 10) {
            P(semid, SEM_PCB);
            pcb[my_serial].state = STATE_EXITED;
            V(semid, SEM_PCB);

            P(semid, SEM_RQ);
            P(semid, SEM_T);
            ts->running_serial = -1;
            ts->next_interrupt = -1;
            V(semid, SEM_T);

            if (!rqEmpty(rq)) dispatch_from_rq(tau, true);
            else {
                cout << "[" << tau << "] CPU goes idle\n";
                cout.flush();
            }

            V(semid, SEM_RQ);

            cout << "[" << tau << "] Process " << my_serial << ": Exiting\n";
            cout.flush();

            shmdt(rq);
            shmdt(pcb);
            shmdt(ts);
            exit(0);
        }

        // IO burst
        P(semid, SEM_PCB);
        pcb[my_serial].state = STATE_IO;
        V(semid, SEM_PCB);

        schedule_next(1, tau);
        for (int io = io_burst[burst_no]; io > 0; io--) {
            tau = sync_time();
            // cout << tau << ' ' << io << '\n';
            int_flag = 0;
        }

        cout << "[" << tau << "] Process " << my_serial << ": IO burst " << burst_no << " complete\n";
        cout.flush();
        schedule_next(0, tau);
    }

    shmdt(rq);
    shmdt(pcb);
    shmdt(ts);
    return 0;
}