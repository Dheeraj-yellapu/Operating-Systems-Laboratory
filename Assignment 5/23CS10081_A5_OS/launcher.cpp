/* launcher.cpp */
#include "useful.h"

struct ProcInfo {
    int serial, arrival, priority, cpu[11], io[10];
};

static int semid = -1;
static int shmid_t = -1;
static Tmem *ts = nullptr;
static int manager_pid = -1, timer_pid = -1;
static vector<int> child_pids;

void clearprocess(int) {
    kill(timer_pid, SIGINT);
    kill(manager_pid, SIGINT);
    shmdt(ts);
    exit(0);
}

int sync_time() {
    usleep(DELTA_US);
    waittillzero(semid, SEM_SYNC);
    P(semid, SEM_T);
    int t = ts->global_t;
    V(semid, SEM_T);
    return t;
}

static void fork_proc(ProcInfo &p) {
    int c = fork();
    if (c == 0) {
        // Send info to child
        char b[26][16];
        char *a[27];
        int ai = 0;

        a[ai++] = (char *)"./process";
        snprintf(b[0], 16, "%d", p.serial);
        a[ai++] = b[0];
        snprintf(b[1], 16, "%d", p.arrival);
        a[ai++] = b[1];
        snprintf(b[2], 16, "%d", p.priority);
        a[ai++] = b[2];

        for (int i = 0; i < 11; i++)
        {
            snprintf(b[3 + 2 * i], 16, "%d", p.cpu[i]);
            a[ai++] = b[3 + 2 * i];
            if (i < 10)
            {
                snprintf(b[4 + 2 * i], 16, "%d", p.io[i]);
                a[ai++] = b[4 + 2 * i];
            }
        }
        a[ai] = NULL;
        // cout << a[0] << " " << a[1] << " " << a[2] << " _\n";
        execvp("./process", a);
        exit(1);
    }
    else if (c > 0) {
        child_pids.push_back(c);
    } else exit(1);
}

int main() {
    signal(SIGINT, clearprocess);

    ifstream fp("bursts10_input.txt");

    vector<ProcInfo> procs;
    int serial = 0;
    int arrival, priority;

    while (fp >> arrival >> priority) {
        if (arrival == -1) break;

        ProcInfo p;
        p.serial = serial++;
        p.arrival = arrival;
        p.priority = priority;

        for (int i = 0; i < 11; i++) {
            fp >> p.cpu[i];
            // cout << p.cpu[i] << " ";
            if (i < 10){
                fp >> p.io[i];
                // cout << p.io[i] << " ";
            }

        }
        procs.push_back(p);
    }
    fp.close();

    semid = getSemID();
    ts = initT(shmid_t);
    P(semid, SEM_T);
    manager_pid = ts->manager_pid;
    timer_pid = ts->timer_pid;
    V(semid, SEM_T);

    cout << "[0] Launcher Ready\n";
    cout.flush();

    int idx = 0, tau = 0;
    fork_proc(procs[idx++]);
    usleep(DELTA_US + 3 * DELTA2_US);

    while (idx < (int)procs.size()) {
        int target = procs[idx].arrival;
        while (tau < target) {
            tau = sync_time();
            // cout << tau << " " << idx << " \n";
        }

        fork_proc(procs[idx++]);
    }

    for (int pid : child_pids){
        waitpid(pid, NULL, 0);
    }

    cout << "[Launcher] All processes exited\n";
    cout.flush();
    clearprocess(0);
    return 0;
}