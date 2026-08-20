#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <pthread.h>

#define MAXWORKER 100

#define SCALE_FACTOR 20000

#define START 1
#define WAITING 2
#define WORKING 3
#define FINISHED 4

#define PENDING 1
#define DONE 2

#define FOO 1
#define BAR 2
#define QUIT 3

int fn, fm, **fdep, **fprereq, *fassigned, **fworker, *fpstat, *fwstat, *fwinfo;
int bn, bm, **bdep, **bprereq, *bassigned, **bworker, *bpstat, *bwstat, *bwinfo;
int N, M, **DEP, **PREREQ, *WASSIGNED, **WORKER, *PSTAT, *WSTAT, *WINFO, NEXT;

pthread_mutex_t mtx = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t cnd[MAXWORKER];
pthread_barrier_t bop, eop;

void readfile ( char * , char ) ;
void printinfo ( int , int , int ** , int ** , int ** ) ;
void nextprod ( char ) ;
void prodloop ( int , int ) ;

void *wmain ( void * ) ;
void prodwork ( int ) ;
