#include <bits/stdc++.h>
#include <pthread.h>

using namespace std;

#define MAXPART 500
#define MAXWORKER 100

#define PENDING_PSTAT 0
#define DONE_PSTAT 1

#define START_WSTAT 0
#define WORKING_WSTAT 1
#define WAITING_WSTAT 2
#define DONE_WSTAT 3

#define FOOCAR 0
#define BARCAR 1

typedef struct car_info {
    int n, m;
    vector<int> dependency[MAXPART];
    vector<int> prerequisite[MAXPART];
    vector<int> worker_todo[MAXWORKER];
    int assigned[MAXPART];
} car_info;

car_info cars[2];

int m;          
int curr_car;

int PSTAT[MAXPART];
int WSTAT[MAXWORKER];
int WINFO[MAXWORKER];

pthread_barrier_t bop;
pthread_barrier_t eop;
pthread_mutex_t mtx;
pthread_mutex_t print_mtx = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cnd[MAXWORKER];

string shared_line = "";
int active_workers = 0;
