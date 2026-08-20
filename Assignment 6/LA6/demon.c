#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.c"

void demon_loop ( int demonid )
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
      sprintf(msg, "Demon %d arrives (D_CNT = %d, N_CNT = %d, state = %s)", demonid, D_CNT, N_CNT, prst());
      printf("%s\n", msg);
      while (STATE == N_INSIDE) {
         ++(DW_CNT);
         sprintf(msg, "Demon %d waits (DW_CNT = %d)", demonid, DW_CNT);
         printf("%s\n", msg);
         cond_wait(C);
         --(DW_CNT);
      }
      ++(D_CNT);
      if (D_CNT == 1) {
         STATE = D_INSIDE;
         sprintf(msg, "Demon %d enters [house empty] (D_CNT = %d, N_CNT = %d, state = %s)", demonid, D_CNT, N_CNT, prst());
      } else {
         sprintf(msg, "Demon %d enters [other demons present] (D_CNT = %d, N_CNT = %d, state = %s)", demonid, D_CNT, N_CNT, prst());
      }
      printf("%s\n", msg);
      cond_unlock(C);

      usleep((5 + rand() % 6) * 100000);

      cond_lock(C);
      --(D_CNT);
      if (D_CNT == 0) {
         STATE = EMPTY;
         if (NW_CNT > 0) cond_signal(C);
      }
      sprintf(msg, "Demon %d leaves (D_CNT = %d, N_CNT = %d, state = %s)", demonid, D_CNT, N_CNT, prst());
      printf("%s\n", msg);
      cond_unlock(C);

      usleep(1000000 + rand() % 3000000);
   }
}

int main ( int argc, char *argv[] )
{
   int i;

   n = (argc > 1) ? atoi(argv[1]) : 10;

   for (i=0; i<n; ++i) {
      if (!fork()) demon_loop(i);
   }

   signal(SIGINT, p_terminate);
   pause();

   exit(0);
}
