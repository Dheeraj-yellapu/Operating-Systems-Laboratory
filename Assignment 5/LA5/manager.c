#include "common.c"

int main ( )
{
   signal(SIGINT, full_terminate);

   create_resources();
   managerpid = getpid();
   pause();
   remove_resources();
   exit(0);
}
