#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.c"

void nomad_loop ( int nomadid )
{
   char msg[128];

   cond_t C;
   key_t shmkey = ftok("/home",'m'), semkey = ftok("/home",'s');
   C = cond_create(shmkey, semkey);

   Hshmid = shmget(ftok("/home", 'h'), 5 * sizeof(int), 0666);
   H = (int *)shmat(Hshmid, NULL, 0);

   signal(SIGINT, c_terminate);
   srand((unsigned int)getpid());

   while (1) {
      cond_lock(C);
      sprintf(msg, "Nomad %d arrives (N_CNT = %d, D_CNT = %d, state = %s)", nomadid, N_CNT, D_CNT, prst());
      printf("%100s\n", msg);
      while (STATE == D_INSIDE) {
         ++NW_CNT;
         sprintf(msg, "Nomad %d waits (NW_CNT = %d)", nomadid, NW_CNT);
         printf("%100s\n", msg);
         cond_wait(C);
         --(NW_CNT);
      }
      ++(N_CNT);
      if (N_CNT == 1) {
         STATE = N_INSIDE;
         if (NW_CNT > 0) cond_broadcast(C);
         sprintf(msg, "Nomad %d enters [house empty] (N_CNT = %d, D_CNT = %d, state = %s)", nomadid, N_CNT, D_CNT, prst());
      } else {
         sprintf(msg, "Nomad %d enters [other nomads present] (N_CNT = %d, D_CNT = %d, state = %s)", nomadid, N_CNT, D_CNT, prst());
      }
      printf("%100s\n", msg);
      cond_unlock(C);

      usleep((5 + rand() % 6) * 100000);

      cond_lock(C);
      --N_CNT;
      if (N_CNT == 0) {
         STATE = EMPTY;
         if (DW_CNT > 0) cond_broadcast(C);
      }
      sprintf(msg, "Nomad %d leaves (N_CNT = %d, D_CNT = %d, state = %s)", nomadid, N_CNT, D_CNT, prst());
      printf("%100s\n", msg);
      cond_unlock(C);

      usleep(1000000 + rand() % 3000000);
   }
}

int main ( int argc, char *argv[] )
{
   int i;

   n = (argc > 1) ? atoi(argv[1]) : 10;

   for (i=0; i<n; ++i) {
      if (!fork()) nomad_loop(i);
   }

   signal(SIGINT, p_terminate);
   pause();

   exit(0);
}
