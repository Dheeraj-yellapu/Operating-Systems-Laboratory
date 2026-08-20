/*******************************************************
 * Name : Dheeraj Babu
 * Roll : 23CS10081
 *******************************************************/
#include "global.cpp"

// serve_pending
static void serve_pending() {
    vector<int> to_grant;
    queue<int> newRQ, temp = RQ;

    while (!temp.empty()) {
        int worker_id = temp.front();
        temp.pop();
        bool ok = true;
        for (int j = 0; j < M; j++){
            if (REQUEST[worker_id][j] > AVAILABLE[j]) {
                ok = false;
                break;
            }
        }
        if (ok) {
            for (int j = 0; j < M; j++) {
                AVAILABLE[j] -= REQUEST[worker_id][j];
                ALLOCATION[worker_id][j] += REQUEST[worker_id][j];
            }
            cout << "Worker " << worker_id << " granted pending request   [";
            for (int j = 0; j < M; j++) {
                cout << REQUEST[worker_id][j];
                if (j < M - 1) cout << ", ";
            }
            cout << " ]\n";
            print_available();
            flush(cout);
            memset(REQUEST[worker_id], 0, M * sizeof(int));
            to_grant.push_back(worker_id);
        } else {
            newRQ.push(worker_id);
        }
    }
    RQ = newRQ;

    // Signal granted workers. Release RMTX first to avoid lock-order inversion.
    pthread_mutex_unlock(&RMTX);
    for (int worker_id : to_grant) {
        pthread_mutex_lock(&WMTX[worker_id]);
        GRANTED[worker_id] = 1;
        pthread_cond_signal(&WCND[worker_id]);
        pthread_mutex_unlock(&WMTX[worker_id]);
    }
    pthread_mutex_lock(&RMTX);
}

static bool detect_deadlock(bool *finish) {
    int *work = new int[M];
    memcpy(work, AVAILABLE, M * sizeof(int));
    for (int i = 0; i < N; i++) {
        finish[i] = (STATUS[i] == EXITED);
    }

    bool changed = true;
    while (changed) {
        changed = false;
        for (int i = 0; i < N; i++) {
            if (finish[i]) continue;
            int can_all = 1;
            for (int j = 0; j < M; j++)
                if (REQUEST[i][j] > work[j]) {
                    can_all = 0;
                    break;
                }
            if (can_all) {
                for (int j = 0; j < M; j++) {
                    work[j] += ALLOCATION[i][j];
                }
                finish[i] = true;
                changed = true;
            }
        }
    }
    delete[] work;
    for (int i = 0; i < N; i++) {
        if (STATUS[i] == ACTIVE && !finish[i]) return true;
    }
    return false;
}

void *dlhandler_thread(void *arg) {
    while (true) {
        sleep(1);
        pthread_mutex_lock(&RMTX);

        if (NACTIVE == 0) {
            REQTYPE = QUIT;
            pthread_mutex_lock(&SMTX);
            pthread_cond_signal(&SCND);
            pthread_mutex_unlock(&SMTX);
            pthread_mutex_unlock(&RMTX);
            break;
        }

        while (true) {
            bool *finish = new bool[N];
            cout << "\n                                                                      Deadlock detection in progress\n";
            bool deadlock = detect_deadlock(finish);

            cout << "                                                Finish sequence:";
            for (int i = 0; i < N; i++) {
                if (finish[i] && STATUS[i] == ACTIVE) cout << " " << i;
            }
            cout << "\n";

            if (!deadlock) {
                cout << "                                                                                No deadlock detected\n\n";
                flush(cout);
                delete[] finish;
                break;
            }

            cout << "                                                                                   Deadlock detected\n";
            cout << "                    Allocation status:";
            for (int i = 0; i < N; i++) {
                if (STATUS[i] == EXITED) continue;
                int tot = 0;
                for (int j = 0; j < M; j++) {
                    tot += ALLOCATION[i][j];
                }
                cout << " " << i << ":" << tot;
            }
            cout << "\n";

            // Choose victim
            int victim = -1, maxAlloc = -1;
            for (int i = 0; i < N; i++) {
                if (STATUS[i] != ACTIVE || finish[i]) continue;
                int tot = 0;
                for (int j = 0; j < M; j++) {
                    tot += ALLOCATION[i][j];
                }
                if (tot > maxAlloc) {
                    maxAlloc = tot;
                    victim = i;
                } else if (tot == maxAlloc && i < victim) victim = i;
            }
            delete[] finish;
            if (victim == -1) break;

            cout << "                                               Preempting resources from worker "
                 << victim << " with " << maxAlloc << " resources\n";
            cout << flush;

            for (int j = 0; j < M; j++) {
                AVAILABLE[j] += ALLOCATION[victim][j];
                ALLOCATION[victim][j] = 0;
            }

            serve_pending(); // may temporarily release/reacquire RMTX
        }

        pthread_mutex_unlock(&RMTX);
    }
    return NULL;
}
