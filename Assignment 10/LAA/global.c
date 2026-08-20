#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/shm.h>

typedef struct {
   char type;
   char name[23];
   unsigned int size;
   unsigned int firstblock;
} metadata;
