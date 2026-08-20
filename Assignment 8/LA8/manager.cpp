/*******************************************************
 * Name : Dheeraj Babu
 * Roll : 23CS10081
 *******************************************************/

#include "global.cpp"
#include "worker.cpp"
#include "dlhandler.cpp"

void print_waiting_queue() {
    cout << "        Workers waiting: (";
    queue<int> temp = RQ;
    int first = 1;
    while (!temp.empty()) {
        int w = temp.front();
        temp.pop();
        if (!first) cout << ",";
        cout << " " << w;
        first = 0;
    }
    cout << " )\n";
}

// serve pending from manager side (similar but without RMTX)
static void manager_serve_pending() {
    vector<int> to_grant;
    queue<int> newRQ, temp = RQ;
    while (!temp.empty()) {
        int worker_id = temp.front();
        temp.pop();
        bool ok = true;
        for (int j = 0; j < M; j++) {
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
                cout << " " << REQUEST[worker_id][j];
                if (j < M - 1) cout << ",";
            }
            cout << " ]\n";
            print_available();
            flush(cout);
            memset(REQUEST[worker_id], 0, M * sizeof(int));
            to_grant.push_back(worker_id);
        }
        else {
            newRQ.push(worker_id);
        }
    }
    RQ = newRQ;
    print_waiting_queue();

    for (int worker_id : to_grant) {
        pthread_mutex_lock(&WMTX[worker_id]);
        GRANTED[worker_id] = 1;
        pthread_cond_signal(&WCND[worker_id]);
        pthread_mutex_unlock(&WMTX[worker_id]);
    }
}

int main(int argc, char *argv[]) {
    M = 8;
    N = 16;
    R = 32;
    if (argc >= 2) M = atoi(argv[1]);
    if (argc >= 3) N = atoi(argv[2]);
    if (argc >= 4) R = atoi(argv[3]);

    srand(time(NULL));

    // initialisation of global values
    TOTAL = new int[M]();
    AVAILABLE = new int[M]();
    ALLOCATION = new int *[N];
    REQUEST = new int *[N];
    Release_req_arr = new int *[N];
    GRANTED = new int[N]();
    STATUS = new int[N]();
    WMTX = new pthread_mutex_t[N];
    WCND = new pthread_cond_t[N];
    worker_tids = new pthread_t[N];

    for (int i = 0; i < N; i++) {
        ALLOCATION[i] = new int[M]();
        REQUEST[i] = new int[M]();
        Release_req_arr[i] = new int[M]();
        STATUS[i] = ACTIVE;
        GRANTED[i] = 0;
        pthread_mutex_init(&WMTX[i], NULL);
        pthread_cond_init(&WCND[i], NULL);
    }

    for (int j = 0; j < M; j++) {
        TOTAL[j] = AVAILABLE[j] = 8 + rand() % 25;
    }
    NACTIVE = N;

    cout << "                          TOTAL = [";
    for (int j = 0; j < M; j++) {
        cout << TOTAL[j];
        if (j < M - 1) cout << ", ";
    }
    cout << " ]\n";
    flush(cout);

    pthread_create(&dlhandler_tid, NULL, dlhandler_thread, NULL);

    WorkerArg *wargs = new WorkerArg[N];
    for (int i = 0; i < N; i++) {
        wargs[i].worker_id = i;
        pthread_create(&worker_tids[i], NULL, worker_thread, &wargs[i]);
    }

    while (1) {
        pthread_mutex_lock(&SMTX);
        pthread_cond_wait(&SCND, &SMTX);
        pthread_mutex_unlock(&SMTX);

        if (REQTYPE == QUIT) break;

        int worker_id = REQFROM;
        if (REQTYPE == RELEASE) {
            for (int j = 0; j < M; j++) {
                AVAILABLE[j] += Release_req_arr[worker_id][j];
                ALLOCATION[worker_id][j] -= Release_req_arr[worker_id][j];
            }
            memset(Release_req_arr[worker_id], 0, M * sizeof(int)); // reset
            print_available();
            manager_serve_pending();
            // Ack worker
            pthread_mutex_lock(&AMTX);
            pthread_cond_signal(&ACND);
            pthread_mutex_unlock(&AMTX);
        } else { // ALLOCATE
            bool ok = true;
            for (int j = 0; j < M; j++) {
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
                cout << "Worker " << worker_id << " granted request\n";
                print_available();
                flush(cout);
                memset(REQUEST[worker_id], 0, M * sizeof(int));
                // Granted worker can proceed
                pthread_mutex_lock(&WMTX[worker_id]);
                GRANTED[worker_id] = 1;
                pthread_cond_signal(&WCND[worker_id]);
                pthread_mutex_unlock(&WMTX[worker_id]);
                // Ack
                pthread_mutex_lock(&AMTX);
                pthread_cond_signal(&ACND);
                pthread_mutex_unlock(&AMTX);
            } else {
                cout << "Worker " << worker_id << " has to wait\n";
                RQ.push(worker_id);
                print_waiting_queue();
                flush(cout);
                // Ack (worker will wait on WCND after this)
                pthread_mutex_lock(&AMTX);
                pthread_cond_signal(&ACND);
                pthread_mutex_unlock(&AMTX);
            }
        }
    }

    for (int i = 0; i < N; i++) {
        pthread_join(worker_tids[i], NULL);
    }
    cout << "                                                                       All workers left\n";
    flush(cout);
    pthread_join(dlhandler_tid, NULL);

    // Cleanup :( (will face issue when not done)
    for (int i = 0; i < N; i++) {
        delete[] ALLOCATION[i];
        delete[] REQUEST[i];
        delete[] Release_req_arr[i];
        pthread_mutex_destroy(&WMTX[i]);
        pthread_cond_destroy(&WCND[i]);
    }
    delete[] TOTAL;
    delete[] AVAILABLE;
    delete[] ALLOCATION;
    delete[] REQUEST;
    delete[] Release_req_arr;
    delete[] GRANTED;
    delete[] STATUS;
    delete[] WMTX;
    delete[] WCND;
    delete[] worker_tids;
    delete[] wargs;
    return 0;
}
