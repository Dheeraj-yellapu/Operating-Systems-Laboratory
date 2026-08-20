#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <signal.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <bits/stdc++.h>
#include "cond.c"

#define TOKEN_MTX 1
#define TOKEN_CND 2
#define TOKEN_HOUSE 3

#define EMPTY        0
#define DEMON_INSIDE 1
#define NOMAD_INSIDE 2

using namespace std;

typedef struct House{
    int state,demon_count, nomad_count, demon_wait, nomad_wait;
} House;


House* H = NULL;
cond_t CV;


void sigint_handler(int sig){
    shmdt(H);
    exit(0);
}

void nomad(int id){
    while(1){
        cond_lock(CV);
        while(H->state == DEMON_INSIDE){
            H->nomad_wait++;
            cout << "\t\tNomad " << id << " waits (NW_CNT = " << H->nomad_wait << ")\n";
            cout.flush();
            cond_wait(CV);
            H->nomad_wait--;
        }
        H->nomad_count++;
        if(H->nomad_count == 1){
            H->state = NOMAD_INSIDE;
            cout << "\t\tNomad " << id << " enters [house empty] (N_CNT = " << H->nomad_count << ", D_CNT = " << H->demon_count << ", state = N_INSIDE)\n";
            cout.flush();
            if(H->nomad_wait > 0) cond_broadcast(CV);
        } else {
            cout << "\t\tNomad " << id << " enters [other nomads present] (N_CNT = " << H->nomad_count << ", D_CNT = " << H->demon_count << ", state = N_INSIDE)\n";
            cout.flush();
        }
        cond_unlock(CV);

        usleep(500000 + rand() % 500000);

        cond_lock(CV);
        H->nomad_count--;
        if(H->nomad_count == 0){
            H->state = EMPTY;
            cout << "\t\tNomad " << id << " leaves (N_CNT = " << H->nomad_count << ", D_CNT = " << H->demon_count << ", state = EMPTY)\n";
            cout.flush();
            if(H->demon_wait > 0) cond_broadcast(CV);
        } else {
            cout << "\t\tNomad " << id << " leaves (N_CNT = " << H->nomad_count << ", D_CNT = " << H->demon_count << ", state = N_INSIDE)\n";
            cout.flush();
        }
        cond_unlock(CV);

        usleep(1000000 + rand() % 4000000);

        cond_lock(CV);
        cout << "\t\tNomad " << id << " arrives (N_CNT = " << H->nomad_count << ", D_CNT = " << H->demon_count << ", state = " << (H->state == EMPTY ? "EMPTY" : H->state == DEMON_INSIDE ? "D_INSIDE" : "N_INSIDE") << ")\n";
        cout.flush();
        cond_unlock(CV);
    }
}

int main(int argc, char* argv[]){
    int n = ((argc > 1) ? atoi(argv[1]) : 10);

    key_t token1 = ftok("manager.cpp", TOKEN_MTX);
    key_t token2 = ftok("manager.cpp", TOKEN_CND);
    key_t token3 = ftok("manager.cpp", TOKEN_HOUSE);

    CV.semids = semget(token1, 2, 0666);
    CV.shmid = shmget(token2, sizeof(int), 0666);

    int shmid_house = shmget(token3, sizeof(House), 0666);
    H = (House*)shmat(shmid_house, NULL, 0);

    signal(SIGINT, sigint_handler);
    for(int i = 0; i < n; i++){
        pid_t pid = fork();
        if(pid == 0){
            srand(getpid());
            cond_lock(CV);
            cout << "\t\tNomad " << i << " arrives (N_CNT = " << H->nomad_count << ", D_CNT = " << H->demon_count << ", state = " << (H->state == EMPTY ? "EMPTY" : H->state == DEMON_INSIDE ? "D_INSIDE" : "N_INSIDE") << ")\n";
            cout.flush();
            cond_unlock(CV);
            nomad(i);
            shmdt(H);
            exit(0);
        }
    }

    for(int i = 0; i < n; i++) {
        wait(NULL);
    }
    shmdt(H);
    return 0;
}
