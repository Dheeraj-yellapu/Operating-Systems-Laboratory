#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.c"

int main ( )
{
   cond_t C;
   key_t shmkey = ftok("/home",'m'), semkey = ftok("/home",'s');
   C = cond_create(shmkey, semkey);
   cond_init(C);

   Hshmid = shmget(ftok("/home", 'h'), 5 * sizeof(int), 0666 | IPC_CREAT);
   H = (int *)shmat(Hshmid, NULL, 0);
   STATE = EMPTY; D_CNT = N_CNT = DW_CNT = NW_CNT = 0;
   shmdt(H);

   printf("Hit return after killing the demons and the nomads..."); fflush(stdout);
   while(getchar() != '\n');

   cond_destroy(C);
   shmctl(Hshmid, IPC_RMID, NULL);

   exit(0);
}
