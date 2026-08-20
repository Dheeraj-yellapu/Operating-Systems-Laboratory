void read_car_info(char *fname, int cartype) {
    FILE *fp;
    fp = (FILE *)fopen(fname, "r");
    if(fp == NULL) {
        cout << "Error in opening file " << fname << "\n";
        exit(1);
    }

    int n, m;
    fscanf(fp, "%d %d", &n, &m);
    cars[cartype].n = n;
    cars[cartype].m = m;

    for (int i=0; i<n; ++i) {
        int partid, workerid;
        fscanf(fp, "%d %d", &partid, &workerid);
        cars[cartype].worker_todo[workerid].push_back(partid);
        cars[cartype].assigned[partid] = workerid;
        while (1) {
            int dep;
            fscanf(fp, "%d", &dep);
            if (dep == -1) break;
            cars[cartype].dependency[partid].push_back(dep);
            cars[cartype].prerequisite[dep].push_back(partid);
        }
    }

    fclose(fp);
}

void print_car_info(int cartype) {
    cout << "    Dependencies\n";
    for (int i=0; i<cars[cartype].n; ++i) {
        cout << "    " << setw(2) << i << " -> ";
        for (auto dep : cars[cartype].dependency[i]) {
            cout << " " << dep;
        }
        cout << "\n";
    }

    cout << "\n    Prerequisites\n";
    for (int i=0; i<cars[cartype].n; ++i) {
        cout << "    " << setw(2) << i << " <- ";
        for (auto pre : cars[cartype].prerequisite[i]) {
            cout << " " << pre;
        }
        cout << "\n";
    }

    cout << "\n    Worker assignment\n";
    for(int i=0; i<cars[cartype].m; ++i) {
        cout << "    " << setw(2) << i << " : ";
        for (auto part : cars[cartype].worker_todo[i]) {
            cout << " " << part;
        }
        cout << "\n";
    }
}

void print_workers(int no_worker) {
    cout << " ";
    for(int i = 0; i < no_worker; i++) {
        cout << " WORKER " << setw(6) << left << i;
    }
    cout << "\n";
    cout << " ";

    for(int i = 0; i < no_worker; i++) {
        cout << " " << setw(13) << left << "--------";
    }
    cout << "\n";
}

void manager_exe(int n1, int n2, char *fooname, char *barname) {
    read_car_info(fooname, FOOCAR);
    read_car_info(barname, BARCAR);

    cout << "+++ Foocar\n\n";
    print_car_info(FOOCAR);
    cout << "+++ Barcar\n\n";
    print_car_info(BARCAR);

    m = max(cars[FOOCAR].m, cars[BARCAR].m);

    int pointer = 0;
    int f_pointer = 0, b_pointer = 0;
    int car_order[1000];
    while(f_pointer < n1 && b_pointer < n2) {
        car_order[pointer++] = FOOCAR;
        f_pointer++;
        car_order[pointer++] = BARCAR;
        b_pointer++;
    }
    while(f_pointer < n1) {
        car_order[pointer++] = FOOCAR;
        f_pointer++;
    }
    while(b_pointer < n2) {
        car_order[pointer++] = BARCAR;
        b_pointer++;
    }

    // Init barries and mutex
    pthread_barrier_init(&bop, NULL, m+1);
    pthread_barrier_init(&eop, NULL, m+1);
    pthread_mutex_init(&mtx, NULL);
    for(int i = 0; i < m; i++) {
        pthread_cond_init(&cnd[i], NULL);
    }

    pthread_t workers[m];
    int wids[m];
    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_JOINABLE);

    for(int i = 0; i < m; i++) {
        wids[i] = i;
        if(pthread_create(&workers[i], &attr, worker_main, &wids[i]) != 0) {
            cout << "Error in creating thread for worker " << i << "\n";
            exit(1);
        }
    }
    pthread_attr_destroy(&attr);

    for(int i = 0; i < pointer; i++) {
        int car_type = car_order[i];
        pthread_mutex_lock(&mtx);
        curr_car = car_type;
        for(int i = 0; i < cars[car_type].n; i++) {
            PSTAT[i] = PENDING_PSTAT;
        }
        for(int i = 0; i < cars[car_type].m; i++) {
            WSTAT[i] = START_WSTAT;
        }
        pthread_mutex_unlock(&mtx);

        cout << "\n+++ Production of a " << (curr_car == FOOCAR ? "foocar" : "barcar") << " begins\n";
        print_workers(m);

        pthread_barrier_wait(&bop);

        pthread_barrier_wait(&eop);
    }

    pthread_mutex_lock(&mtx);
    curr_car = -1;
    pthread_mutex_unlock(&mtx);

    cout << "\n+++ All productions completed\n";
    print_workers(m);

    pthread_barrier_wait(&bop);
    pthread_barrier_wait(&eop);

    for(int i = 0; i < m; i++) {
        pthread_join(workers[i], NULL);
    }

    pthread_barrier_destroy(&bop);
    pthread_barrier_destroy(&eop);
    pthread_mutex_destroy(&mtx);
    for(int i = 0; i < m; i++) {
        pthread_cond_destroy(&cnd[i]);
    }
}