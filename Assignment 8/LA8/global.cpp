/*******************************************************
 * Name : Dheeraj Babu
 * Roll : 23CS10081
 *******************************************************/

#ifndef GLOBAL_CPP_INCLUDED
#define GLOBAL_CPP_INCLUDED

#include <bits/stdc++.h>
#include <pthread.h>
#include <unistd.h>
#include <time.h>

int genallocationreq(int TOT[], int ALLOC[], int REQ[], int m);
int genreleasereq(int ALLOC[], int REL[], int m);

using namespace std;

// Request types
#define ALLOCATE 0
#define RELEASE 1
#define QUIT 2

// Thread status
#define ACTIVE 0
#define EXITED 1

int M, N, R;

int *TOTAL;
int *AVAILABLE;
int **ALLOCATION;
int **REQUEST;
int **Release_req_arr;
int *GRANTED;

int REQFROM;
int REQTYPE;
int NACTIVE;
int *STATUS;

queue<int> RQ;

pthread_mutex_t RMTX = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t SMTX = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t SCND = PTHREAD_COND_INITIALIZER;
pthread_mutex_t AMTX = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t ACND = PTHREAD_COND_INITIALIZER;
pthread_mutex_t *WMTX;
pthread_cond_t *WCND;

pthread_t *worker_tids;
pthread_t dlhandler_tid;

void print_available()
{
    cout << "                       AVAILABLE = [";
    for (int j = 0; j < M; j++) {
        cout << AVAILABLE[j];
        if (j < M - 1) cout << ", ";
    }
    cout << " ]\n";
}

#endif
