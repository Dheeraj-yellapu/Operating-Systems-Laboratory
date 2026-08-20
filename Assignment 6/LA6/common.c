#include "cond.c"

#define EMPTY 0
#define D_INSIDE -1
#define N_INSIDE 1

int n, Hshmid, *H;
char state[64];

#define STATE H[0]
#define D_CNT H[1]
#define N_CNT H[2]
#define DW_CNT H[3]
#define NW_CNT H[4]

void c_terminate ( int sig )
{
   shmdt(H);
   exit(0);
}

void p_terminate ( int sig )
{
   int i;

   for (i=0; i<n; ++i) wait(NULL);
   exit(0);
}

char *prst ( )
{
   switch (STATE) {
      case EMPTY: sprintf(state, "EMPTY"); break;
      case D_INSIDE: sprintf(state, "D_INSIDE"); break;
      case N_INSIDE: sprintf(state, "N_INSIDE"); break;
      default: sprintf(state, "UNKNOWN"); break;
   }
   return state;
}
