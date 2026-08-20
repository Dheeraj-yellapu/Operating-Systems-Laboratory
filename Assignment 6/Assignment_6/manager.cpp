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

int main(){
    key_t token1 = ftok("manager.cpp", TOKEN_MTX);
    key_t token2 = ftok("manager.cpp", TOKEN_CND);
    key_t token3 = ftok("manager.cpp", TOKEN_HOUSE);

    cond_t CV = cond_create(token1, token2);
    cond_init(CV);

    int shmid_house = shmget(token3, sizeof(House), 0666 | IPC_CREAT | IPC_EXCL);
    House* H = (House*)shmat(shmid_house, NULL, 0);
    H->state = EMPTY;
    H->demon_count = H->nomad_count = H->demon_wait = H->nomad_wait = 0;

    cout << "Manager ready. Press <Enter> to destroy IPC resources and exit.\n";
    getchar();
    
    shmdt(H);
    shmctl(shmid_house, IPC_RMID, NULL);
    cond_destroy(CV);
    cout << "Manager: resources removed.\n";
    return 0;
}
