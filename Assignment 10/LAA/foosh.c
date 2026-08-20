#include "diskutils.c"

char CWD[4096];
int CBN;

void setcwd ( char *name )
{
   char stack[128][32];
   int top = -1, i;
   char *p, *q;

   if ( (name[0] != '/') || (!strcmp(CWD, "")) ) {
      p = CWD;
      while (1) {
         q = strchr(p, '/');
         if (q == NULL) {
            ++top;
            strcpy(stack[top], p);
            break;
         } else {
            *q = '\0';
            ++top;
            strcpy(stack[top], p);
            p = q + 1;
         }
      }
   }

   p = (name[0] == '/') ? name + 1 : name;
   while (1) {
      q = strchr(p, '/');
      if (q != NULL) *q = '\0';
      if (!strcmp(p, ".")) {          /* do nothing */
      } else if (!strcmp(p, "..")) {  /* go to parent directory */
         if (top >= 0) --top;         /* unless at the root */
      } else {
          ++top;
          strcpy(stack[top], p);
      }
      if (q == NULL) break;
      p = q + 1;
   }

   p = CWD;
   for (i=0; i<=top; ++i) {
      if (i>0) { *p = '/'; ++p; }
      sprintf(p, "%s", stack[i]);
      p += strlen(stack[i]);
   }
   *p = '\0';
}

void cd ( char *name )
{
   loc L;
   char *namecopy;

   if ((name == NULL) || (!strcmp(name, ""))) {
      CBN = RBN;
      strcpy(CWD, "");
      return;
   }

   if (name[strlen(name)-1] == '/') name[strlen(name)-1] = '\0';
   namecopy = strdup(name);
   L = locate(name, NULL, NULL, CBN);
   if ( (L.selftype != 'd') || (L.selfbno == 0) ) {
      fprintf(stderr, "*** Error: unable to change to directory %s\n", namecopy);
      free(namecopy);
      return;
   }

   CBN = L.selfbno;
   setcwd(namecopy);
   free(namecopy);
}

void userloop ( )
{
   char line[1024], cmd[1024], *arg;

   while (1) {
      printf("[foosh] VD:%s> ", CWD); fflush(stdout);
      fgets(line, 1024, stdin); line[strlen(line)-1] = '\0';
      if (!strcmp(line, "")) continue;
      sscanf(line, "%s", cmd); arg = line + strlen(cmd) + 1;
      if (!strcmp(cmd, "exit") || !strcmp(cmd, "quit")) return;
      if (!strcmp(cmd, "dir")) { dir(CBN); continue; }
      if (!strcmp(cmd, "ls")) { ls(arg,CBN); continue; }
      if (!strcmp(cmd, "md") || !strcmp(cmd, "mkdir")) { md(arg,CBN); continue; }
      if (!strcmp(cmd, "cd") || !strcmp(cmd, "chdir")) { cd(arg); continue; }
      if (!strcmp(cmd, "cp") || !strcmp(cmd, "copy")) { cp(arg,CBN); continue; }
      if (!strcmp(cmd, "prn") || !strcmp(cmd, "type")) { prn(arg,CBN); continue; }
      printf("*** Unknown command: %s\n", cmd);
   }
}

int main ( )
{
   srand((unsigned int)getpid());

   joindisk();
   CBN = RBN;
   strcpy(CWD, "");

   userloop();

   leavedisk();

   exit(0);
}
