#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

void f ( int n )
{
   printf("Process with PID = %d calls f(%d)\n", getpid(), n);
   fflush(stdout);
   if (n >= 2) {
      if (fork()) f(n-1); else f(n-2);
   }
   printf("Process with PID = %d leaves f(%d)\n", getpid(), n);
   fflush(stdout);
}

int main ( int argc, char *argv[] )
{
   int n;

   n = (argc == 1) ? 3 : atoi(argv[1]);
   f(n);
   exit(0);
}
