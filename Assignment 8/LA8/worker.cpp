/*******************************************************
 * Name : Dheeraj Babu
 * Roll : 23CS10081
 *******************************************************/
#include "global.cpp"

struct WorkerArg {
    int worker_id;
};



void *worker_thread(void *arg) {
    int worker_id = ((WorkerArg *)arg)->worker_id;
    int *req = new int[M];
    int *rel = new int[M];
    int done = 0;
    bool first = true;

    while (done < R) {
        usleep(200000 + rand() % 300001); // 200-500ms

        int type, status;
        if (first) {
            type = ALLOCATE;
            do {
                status = genallocationreq(TOTAL, ALLOCATION[worker_id], req, M);
            } while (!status);
            first = false;
        }
        else {
            if (rand() % 3 == 0) {
                type = ALLOCATE;
                status = genallocationreq(TOTAL, ALLOCATION[worker_id], req, M);
            }
            else {
                type = RELEASE;
                status = genreleasereq(ALLOCATION[worker_id], rel, M);
            }
            if (!status) continue;
        }

        // Place request
        pthread_mutex_lock(&RMTX);
        REQFROM = worker_id;
        REQTYPE = type;

        if (type == ALLOCATE) {
            memcpy(REQUEST[worker_id], req, M * sizeof(int));
            cout << "Worker " << worker_id << " makes allocation request  [";
            for (int j = 0; j < M; j++) {
                cout << " " << req[j];
                if (j < M - 1) cout << ",";
            }
            cout << " ]\n";
        } else {
            memcpy(Release_req_arr[worker_id], rel, M * sizeof(int));
            cout << "Worker " << worker_id << " makes release request     [";
            for (int j = 0; j < M; j++) {
                cout << " " << rel[j];
                if (j < M - 1) cout << ",";
            }
            cout << " ]\n";
        }
        flush(cout);

        pthread_mutex_lock(&SMTX);
        pthread_cond_signal(&SCND);
        pthread_mutex_unlock(&SMTX);
        pthread_mutex_lock(&AMTX);
        pthread_cond_wait(&ACND, &AMTX);
        pthread_mutex_unlock(&AMTX);
        pthread_mutex_unlock(&RMTX);

        done++;

        if (type == ALLOCATE) {
            pthread_mutex_lock(&WMTX[worker_id]);
            while (!GRANTED[worker_id]) {
                pthread_cond_wait(&WCND[worker_id], &WMTX[worker_id]);
            }
            GRANTED[worker_id] = 0;
            pthread_mutex_unlock(&WMTX[worker_id]);
        }
    }

    // Release of all resources
    pthread_mutex_lock(&RMTX);
    REQFROM = worker_id;
    REQTYPE = RELEASE;
    memcpy(Release_req_arr[worker_id], ALLOCATION[worker_id], M * sizeof(int));

    cout << "\tWorker " << worker_id << " going to quit\n";
    cout << "\tReleasing allocation        [";
    for (int j = 0; j < M; j++) {
        cout << Release_req_arr[worker_id][j];
        if (j < M - 1) cout << ", ";
    }
    cout << " ]\n";
    flush(cout);

    pthread_mutex_lock(&SMTX);
    pthread_cond_signal(&SCND);
    pthread_mutex_unlock(&SMTX);

    pthread_mutex_lock(&AMTX);
    pthread_cond_wait(&ACND, &AMTX);
    pthread_mutex_unlock(&AMTX);
    pthread_mutex_unlock(&RMTX);

    // Mark exited
    pthread_mutex_lock(&RMTX);
    STATUS[worker_id] = EXITED;
    NACTIVE--;
    pthread_mutex_unlock(&RMTX);

    delete[] req;
    delete[] rel;
    return NULL;
}
