void print_worker_col(int w, const char *status) {
    int col_space = 14;
    int indent = col_space * w + 1;
    pthread_mutex_lock(&print_mtx);
    for(int i = 0; i < indent; i++) {
        cout << " ";
    }
    cout << status << "\n";
    pthread_mutex_unlock(&print_mtx);
}

void *worker_main(void *arg){
    int w = *((int *)arg);
    char buf[100];

    while(true) {
        pthread_barrier_wait(&bop);

        if(curr_car == -1) {
            print_worker_col(w, "Quit");
            pthread_barrier_wait(&eop);
            pthread_exit(NULL);
        }

        for(int i = 0; i < (int)cars[curr_car].worker_todo[w].size(); i++) {
            int part = cars[curr_car].worker_todo[w][i];
            pthread_mutex_lock(&mtx);

            bool prereq_done = true;
            for(auto &prereq : cars[curr_car].prerequisite[part]) {
                if(PSTAT[prereq] == PENDING_PSTAT) {
                    prereq_done = false;
                    break;
                }
            }

            if(!prereq_done) {
                WSTAT[w] = WAITING_WSTAT;
                WINFO[w] = part;
                snprintf(buf, sizeof(buf), "Wait %d", part);
                print_worker_col(w, buf);
                while(true) {
                    bool waiting = false;
                    for(auto &prereq : cars[curr_car].prerequisite[part]) {
                        if(PSTAT[prereq] == PENDING_PSTAT) {
                            waiting = true;
                            break;
                        }
                    }
                    if(!waiting) break;
                    pthread_cond_wait(&cnd[w], &mtx);
                }
                pthread_mutex_unlock(&mtx);
                print_worker_col(w, "Wake up");
                pthread_mutex_lock(&mtx);
            } 

            WSTAT[w] = WORKING_WSTAT;
            WINFO[w] = part;
            snprintf(buf, sizeof(buf), "Part %d", part);
            print_worker_col(w, buf);

            PSTAT[part] = DONE_PSTAT;

            for(auto &dependent : cars[curr_car].dependency[part]) {
                bool prereq_done = true;
                for(auto &prereq : cars[curr_car].prerequisite[dependent]) {
                    if(PSTAT[prereq] == PENDING_PSTAT) {
                        prereq_done = false;
                        break;
                    }
                }
                if(prereq_done) {
                    int worker_to_wake = cars[curr_car].assigned[dependent];
                    if(WSTAT[worker_to_wake] == WAITING_WSTAT && WINFO[worker_to_wake] == dependent) {
                        pthread_cond_signal(&cnd[worker_to_wake]);
                    }
                }
            }

            pthread_mutex_unlock(&mtx);
        }

        pthread_mutex_lock(&mtx);
        WSTAT[w] = DONE_WSTAT;
        pthread_mutex_unlock(&mtx);
        print_worker_col(w, "All Done");

        pthread_barrier_wait(&eop);
    }
}