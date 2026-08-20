#include "global.c"

#define CREATE 1
#define REMOVE 0

void initdisk ( int shmid, unsigned int memsize )
{
   unsigned char *D, *p;
   unsigned int nblocks, nfree, RBN, i, j, bptr = 0;
   metadata dent;

   D = (unsigned char *)shmat(shmid, NULL, 0);

   nblocks = memsize / 1024;
   nfree = nblocks - 266;
   RBN = 265;
   memcpy(D, &nblocks, 4);
   memcpy(D + 4, &nfree, 4);
   memcpy(D + 8, &RBN, 4);

   for (i=1; i<=8; ++i) {
      p = D + i * 1024;
      for (j=0; j<1024; ++j) p[j] = (unsigned char)0xff;
   }

   for (i=9; i<=264; ++i) {
      p = D + i * 1024;
      for (j=0; j<256; ++j) memcpy(p + 4 * j, &bptr, 4);
   }

   p = D + 265 * 1024;
   dent.type = 'd'; strcpy(dent.name, "."); dent.size = 2; dent.firstblock = 265;
   memcpy(p, &dent, 32);
   dent.type = 'd'; strcpy(dent.name, ".."); dent.size = 0; dent.firstblock = 265;
   memcpy(p + 32, &dent, 32);

   for (i=0; i<=32; ++i) D[1024 + i] = (unsigned char)0;
   D[1057] = (unsigned char)3;

   shmdt(D);
}

int main ( int argc, char *argv[] )
{
   int task = CREATE;
   unsigned memsize = 64;
   int shmid;

   if ((argc > 1) && (argv[1][0] == 'r')) task = REMOVE;
   if (argc > 2) memsize = atoi(argv[2]);

   memsize *= 1048576;

   if (task == CREATE) {
      shmid = shmget(ftok("/", 0), memsize, 0666 | IPC_CREAT | IPC_EXCL);
      initdisk(shmid,memsize);
   } else if (task == REMOVE) {
      shmid = shmget(ftok("/", 0), memsize, 0666);
      shmctl(shmid, IPC_RMID, NULL);
   }

   exit(0);
}
