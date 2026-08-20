#include "global.c"

unsigned char *D;
unsigned int NBLOCKS, NFREEBLOCKS, RBN;

typedef struct {
   int selfbno, parentbno;
   char selftype, parenttype;
} loc;

void joindisk ( )
{
   int shmid;

   shmid = shmget(ftok("/", 0), 0, 0666);
   D = (unsigned char *)shmat(shmid, NULL, 0);

   memcpy(&NBLOCKS, D, 4);
   memcpy(&NFREEBLOCKS, D + 4, 4);
   memcpy(&RBN, D + 8, 4);

   printf("+++ Number of blocks = %u\n", NBLOCKS);
   printf("+++ Number of free blocks = %u\n", NFREEBLOCKS);
   printf("+++ First block of the root directory = %u\n", RBN);
   srand((unsigned int)getpid());
}

void leavedisk ()
{
   memcpy(&NFREEBLOCKS, D + 4, 4);
   printf("+++ Number of free blocks = %u\n", NFREEBLOCKS);
   shmdt(D);
}

int exists ( int DBN, char name[], char *type, int *size )
{
   unsigned char *p;
   metadata dent;
   unsigned int s, d, i, block, nextblock;

   if (!strcmp(name, ".")) { *type = 'd'; return DBN; }
   if (!strcmp(name, "..")) {
      *type = 'd';
      memcpy(&dent, D + DBN * 1024 + 32, 32);
      if (size) *size = dent.size;
      return dent.firstblock;
   }

   block = DBN;
   p = D + block * 1024;
   memcpy(&dent, p, 32);
   s = dent.size;
   i = 2;
   for (d=2; d<s; ++d) {
      memcpy(&dent, p + 32 * i, 32);
      if (!strcmp(name,dent.name)) {
         *type = dent.type;
         if (size) *size = dent.size;
         return dent.firstblock;
      }
      ++i;
      if (i == 32) {
         memcpy(&nextblock, D + 9 * 1024 + 4 * block, 4);
         block = nextblock;
         p = D + block * 1024;
         i = 0;
      }
   }
   *type = 'X';
   if (size) *size = 0;
   return 0;
}

loc locate ( char arg[], int *size, char *lastname, int CBN )
{
   metadata dent;
   loc L;
   int block, SDBN;
   char *p, *q, type;

   if ( (!strcmp(arg, "")) || (!strcmp(arg, "/")) ) {
      L.selfbno = RBN; L.selftype = 'd';
      memcpy(&dent, D + RBN * 1024 + 32, 32);
      L.parentbno = dent.firstblock; L.parenttype = 'd';
      if (size) *size = dent.size;
      if (lastname) strcpy(lastname, "");
      return L;
   }

   if (arg[0] == '/') {  /* absolute address */
      block = RBN;
      p = arg + 1;
   } else {              /* relative address */
      block = CBN;
      p = arg;
   }

   while (1) {
      q = strchr(p, '/');
      if (q) {
         *q = '\0';
         SDBN = exists(block, p, &type, size);
         if (SDBN == 0) {
            L.selftype = L.parenttype = 'X';
            L.selfbno = 0; L.parentbno = block;
            return L;
         }
         block = SDBN;
         p = q + 1;
      } else {
         L.parenttype = 'd'; L.parentbno = block;
         L.selfbno = exists(block, p, &type, size); L.selftype = type;
         if (lastname) strcpy(lastname, p);
         return L;
      }
   }
}

void dir ( int block )
{
   unsigned char *p;
   metadata dent;
   unsigned int s, d, i, nextblock;

   p = D + block * 1024;
   memcpy(&dent, p, 32);
   s = dent.size;
   i = 0;
   for (d=0; d<s; ++d) {
      memcpy(&dent, p + 32 * i, 32);
      if (dent.type == 'd') printf("%24s/", dent.name);
      else printf("%25s", dent.name);
      ++i;
      if (i % 4 == 0) printf("\n");
      if (i == 32) {
         memcpy(&nextblock, D + 9 * 1024 + 4 * block, 4);
         block = nextblock;
         p = D + block * 1024;
         i = 0;
      }
   }
   if (i % 4) printf("\n");
}

void lsdir ( int block )
{
   unsigned char *p;
   metadata dent, subdent;
   unsigned int s, d, i, nextblock;

   p = D + block * 1024;
   memcpy(&dent, p, 32);
   s = dent.size;
   printf("Total %d entries\n", s);
   printf("-----------------------------------------------------------------------\n");
   printf("TYPE                         NAME             SIZE          FIRST BLOCK\n");
   printf("-----------------------------------------------------------------------\n");
   i = 0;
   for (d=0; d<s; ++d) {
      memcpy(&dent, p + 32 * i, 32);
      if (dent.type == 'd') {
         memcpy(&subdent, D + 1024 * dent.firstblock, 32);
         printf(" %c      %24s/       %10u          %u\n", dent.type, dent.name, subdent.size, dent.firstblock);
      } else {
         printf(" %c      %25s       %10u          %u\n", dent.type, dent.name, dent.size, dent.firstblock);
      }
      ++i;
      if (i == 32) {
         memcpy(&nextblock, D + 9 * 1024 + 4 * block, 4);
         block = nextblock;
         p = D + block * 1024;
         i = 0;
      }
   }
   printf("-----------------------------------------------------------------------\n");
}

void ls ( char *name, int CBN )
{
   loc L;
   int size;
   char *namecopy;

   if ((name == NULL) || (!strcmp(name,""))) name = strdup(".");
   if (name[strlen(name)-1] == '/') name[strlen(name)-1] = '\0';
   namecopy = strdup(name);
   L = locate(name, &size, NULL, CBN);
   if (L.selftype == 'X') {
      fprintf(stderr, "*** File/Directory \"%s\" does not exist\n", namecopy);
      free(namecopy);
      return;
   }
   if (L.selftype == 'd') {
      lsdir(L.selfbno);
      free(namecopy);
      return;
   }
   if (L.selftype == 'f') {
      printf("%d\t%c %10u\t%s\n", L.selfbno, L.selftype, size, namecopy);
      free(namecopy);
      return;
   }
   free(namecopy);
   fprintf(stderr, "*** Error: Unknown file type '%c'\n", L.selftype);
}

int getfreeblock ( )
{
   int bno, offset;
   unsigned int tmp;

   while (1) {
      bno = rand() % NBLOCKS;
      offset = 1024 + bno / 8;
      tmp = D[offset];
      if (!(tmp & (1U << (bno % 8)))) continue;
      tmp |= (1U << (bno % 8));
      D[offset] = (unsigned char)tmp;
      memcpy(&NFREEBLOCKS, D + 4, 4);
      --NFREEBLOCKS;
      memcpy(D + 4, &NFREEBLOCKS, 4);
      return bno;
   }
}

int adddirentry ( int pbno, char type, char *name, int size, int firstblock )
{
   unsigned char *p;
   metadata dent;
   int block, nextblock, offset, entryno;

   p = D + pbno * 1024;
   memcpy(&dent, p, 32);
   entryno = offset = dent.size;
   (dent.size)++;
   memcpy(p, &dent, 32);

   block = pbno;
   while (offset >= 32) {
      memcpy(&nextblock, D + 9 * 1024 + 4 * block, 4);
      if (nextblock == 0) nextblock = getfreeblock();
      memcpy(D + 9 * 1024 + 4 * block, &nextblock, 4);
      block = nextblock;
      p = D + block * 1024;
      offset -= 32;
   }
   dent.type = type; strcpy(dent.name, name); dent.size = size; dent.firstblock = firstblock;
   p = D + block * 1024 + 32 * offset;
   memcpy(p, &dent, 32);
   return entryno;
}

void md ( char *name, int CBN )
{
   loc L;
   int fbno;
   metadata dent;
   char lastname[1024];
   unsigned char *p;

   if (name[strlen(name)-1] == '/') name[strlen(name)-1] = '\0';

   if (!strcmp(name, "")) {
      fprintf(stderr, "*** Error: no directory name\n");
      return;
   }
   L = locate(name, NULL, lastname, CBN);
   if ( (L.selftype != 'X') || (L.parenttype != 'd') ) {
      fprintf(stderr, "*** Error: cannot create directory\n");
      return;
   }
   fbno = getfreeblock();
   p = D + fbno * 1024;
   dent.type = 'd'; strcpy(dent.name, "."); dent.size = 2; dent.firstblock = fbno;
   memcpy(p, &dent, 32);
   dent.type = 'd'; strcpy(dent.name, ".."); dent.size = 0; dent.firstblock = L.parentbno;
   memcpy(p + 32, &dent, 32);
   adddirentry(L.parentbno, 'd', lastname, 2, fbno);
}

int freeblock ( unsigned int b )
{
   unsigned int zero = 0, nextb;

   memcpy(&nextb, D + 9 * 1024 + b * 4, 4);
   memcpy(D + 9 * 1024 + b * 4, &zero, 4);
   memcpy(&NFREEBLOCKS, D + 4, 4);
   ++NFREEBLOCKS;
   memcpy(D + 4, &NFREEBLOCKS, 4);
   return nextb;
}

int overwrite ( int dbn, char *name )
{
   int i, d;
   unsigned int s, b, block, nextblock;
   metadata dent;
   unsigned char *p;

   p = D + dbn * 1024;
   memcpy(&dent, p, 32);
   block = dent.firstblock;
   s = dent.size;
   i = 2; d = 2;
   for (d=2; d<s; ++d) {
      memcpy(&dent, p + 32 * i, 32);
      if (!strcmp(name,dent.name)) {
         b = dent.firstblock;
         while (b != 0) b = freeblock(b);
         return d;
      }
      ++i;
      if (i == 32) {
         memcpy(&nextblock, D + 9 * 1024 + 4 * block, 4);
         block = nextblock;
         p = D + block * 1024;
         i = 0;
      }
   }
   return -1;
}

void zeroize ( unsigned char buffer[] )
{
   int i;

   for (i=0; i<1024; ++i) buffer[i] = '\0';
}

void setfilesize ( unsigned int block, unsigned int offset, int nbytes )
{
   metadata dent;
   unsigned int nextblock;

   while (offset >= 32) {
      memcpy(&nextblock, D + 9 * 1024 + 4 * block, 4);
      block = nextblock;
      offset -= 32;
   }
   memcpy(&dent, D + block * 1024 + 32 * offset, 32);
   dent.size = nbytes;
   memcpy(D + block * 1024 + 32 * offset, &dent, 32);
}

void setfirstblock ( unsigned int block, unsigned int offset, unsigned int fbno )
{
   metadata dent;
   unsigned int nextblock;

   while (offset >= 32) {
      memcpy(&nextblock, D + 9 * 1024 + 4 * block, 4);
      block = nextblock;
      offset -= 32;
   }
   memcpy(&dent, D + block * 1024 + 32 * offset, 32);
   dent.firstblock = fbno;
   memcpy(D + block * 1024 + 32 * offset, &dent, 32);
}

metadata getdent ( unsigned int block, unsigned int offset )
{
   metadata dent;
   unsigned int nextblock;

   while (offset >= 32) {
      memcpy(&nextblock, D + 9 * 1024 + 4 * block, 4);
      block = nextblock;
      offset -= 32;
   }
   memcpy(&dent, D + block * 1024 + 32 * offset, 32);
   return dent;
}

void HD2VD ( char *src, char *dst, int CBN )
{
   FILE *fp;
   unsigned char buffer[1024];
   char *slastname, *lastname, ltype, ch;
   unsigned int DBN, DOFF, nbytes, block, nextblock, idx, tmp;
   loc L;
   int fbset;

   fp = (FILE *)fopen(src, "r");
   if (fp == NULL) {
      fprintf(stderr, "*** Error: Unable to read input file %s\n", src);
      return;
   }

   if ((strcmp(dst,"/")) && (dst[strlen(dst)-1] == '/')) dst[strlen(dst)-1] = '\0';
   L = locate(dst, NULL, NULL, CBN);
   if (L.parenttype != 'd') {
      fprintf(stderr, "*** Error: Cannot create file %s\n", dst);
      return;
   }

   slastname = strrchr(src, '/');
   if (slastname) { ++slastname; } else { slastname = src; }
   lastname = strrchr(dst, '/');
   if (lastname) { ++lastname; } else { lastname = dst; }
   if (L.selftype == 'd') {             /* destination is a directory */
      DBN = L.selfbno;
      lastname = slastname;
   } else if (L.selftype == 'f') {      /* destination is an existing file */
      DBN = L.parentbno;
   } else if (L.selftype == 'X') {      /* destination is a non-existing file */
      DBN = L.parentbno;
   }

   exists(DBN, lastname, &ltype, NULL);
   if (ltype == 'f') DOFF = overwrite(DBN, lastname);
   else if (ltype == 'X') DOFF = adddirentry(DBN, 'f', lastname, 0, 0);

   nbytes = 0; zeroize(buffer); idx = 0;
   fbset = 0;
   while (1) {
      fscanf(fp, "%c", &ch);
      if (feof(fp)) break;
      if (idx == 0) {
         nextblock = getfreeblock();
         if (!fbset) {
            setfirstblock(DBN, DOFF, nextblock);
            fbset = 1;
         } else {
            memcpy(D + 9 * 1024 + block * 4, &nextblock, 4);
         }
         tmp = D[1024 + nextblock / 8];
         tmp |= (1U << (nextblock % 8));
         D[1024 + nextblock / 8] = (unsigned char)tmp;
      }

      buffer[idx] = ch;
      ++idx; ++nbytes;
      if (idx == 1024) {
         memcpy(D + 1024 * nextblock, buffer, 1024);
         block = nextblock;
         idx = 0;
         zeroize(buffer);
      }
   }
   if (idx != 0) memcpy(D + 1024 * nextblock, buffer, 1024);
   setfilesize(DBN, DOFF, nbytes);

   fclose(fp);
}

void VD2VD ( char *src, char *dst, int CBN )
{
   loc SL, DL;
   char slastname[32], dlastname[32], stype, dtype;
   unsigned int SBN, DBN, DOFF, tmp;
   unsigned int sbno, snbno, dbno, dnbno, fbset = 0;
   int fsize;

   SL = locate(src, NULL, slastname, CBN);
   if ( (SL.selftype != 'f') || (SL.parenttype != 'd') ) {
      fprintf(stderr, "*** Error: cannot copy source file\n");
      return;
   }
   SBN = exists(SL.parentbno, slastname, &stype, &fsize);

   if ((strcmp(dst,"/")) && (dst[strlen(dst)-1] == '/')) dst[strlen(dst)-1] = '\0';
   DL = locate(dst, NULL, dlastname, CBN);
   if (DL.selftype == 'd') {             /* destination is a directory */
      DBN = DL.selfbno;
      strcpy(dlastname,slastname);
   } else if (DL.selftype == 'f') {      /* destination is an existing file */
      DBN = DL.parentbno;
   } else if (DL.selftype == 'X') {      /* destination is a non-existing file */
      DBN = DL.parentbno;
   }

   exists(DBN, dlastname, &dtype, NULL);
   if (dtype == 'f') DOFF = overwrite(DBN, dlastname);
   else if (dtype == 'X') DOFF = adddirentry(DBN, 'f', dlastname, 0, 0);

   setfilesize(DBN, DOFF, fsize);
   sbno = SBN;
   dbno = DBN;
   while (sbno != 0) {
      dnbno = getfreeblock();
      if (!fbset) {
         setfirstblock(DBN, DOFF, dnbno);
         fbset = 1;
      } else {
         memcpy(D + 9 * 1024 + dbno * 4, &dnbno, 4);
      }
      tmp = D[1024 + dnbno / 8];
      tmp |= (1U << (dnbno % 8));
      D[1024 + dnbno / 8] = (unsigned char)tmp;

      memcpy(D + 1024 * dnbno, D + 1024 * sbno, 1024);
      dbno = dnbno;
      memcpy(&snbno, D + 9 * 1024 + sbno * 4, 4);
      sbno = snbno;
   }
}

void VD2HD ( char *src, char *dst, int CBN )
{
   loc L;
   char lastname[32];
   int size, block, nextblock, i, offset;
   FILE *fp;

   L = locate(src, &size, lastname, CBN);
   if ( (L.selftype != 'f') || (L.parenttype != 'd') ) {
      fprintf(stderr, "*** Error: cannot open file\n");
      return;
   }

   fp = (FILE *)fopen(dst, "w");
   if (fp == NULL) {
      fprintf(stderr, "*** Error: cannot open destination file\n");
      return;
   }
   
   block = L.selfbno;
   offset = 0;
   for (i=0; i<size; ++i) {
      fprintf(fp, "%c", D[1024 * block + offset]);
      ++offset;
      if (offset == 1024) {
         memcpy(&nextblock, D + 9 * 1024 + block * 4, 4);
         block = nextblock;
         offset = 0;
      }
   }

   fclose(fp);
}

void cp ( char *arg, int CBN )
{
   char *src, *dst, *p;

   p = strchr(arg, ' ');
   if (p == NULL) {
      fprintf(stderr, "*** Error: Source and destination needed\n");
      return;
   }
   *p = '\0';
   src = arg;
   dst = p + 1;
   if ( (src[0] == '`') && (dst[0] != '`') ) HD2VD(src + 1, dst, CBN);
   else if ( (src[0] != '`') && (dst[0] != '`') ) VD2VD(src, dst, CBN);
   else if ( (src[0] != '`') && (dst[0] == '`') ) VD2HD(src, dst + 1, CBN);
}

void prn ( char *name, int CBN )
{
   loc L;
   char lastname[32];
   int size, block, nextblock, i, offset;

   L = locate(name, &size, lastname, CBN);
   if ( (L.selftype != 'f') || (L.parenttype != 'd') ) {
      fprintf(stderr, "*** Error: cannot open file\n");
      return;
   }

   block = L.selfbno;
   offset = 0;
   for (i=0; i<size; ++i) {
      printf("%c", D[1024 * block + offset]);
      ++offset;
      if (offset == 1024) {
         memcpy(&nextblock, D + 9 * 1024 + block * 4, 4);
         block = nextblock;
         offset = 0;
      }
   }
}
