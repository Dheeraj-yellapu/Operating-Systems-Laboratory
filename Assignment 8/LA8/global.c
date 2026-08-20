#define MAX_M 64
#define MAX_N 64
#define MIN_INSTANCE 8
#define MAX_INSTANCE 32

#define RELEASE_REQ 0
#define ALLOCATION_REQ 1
#define QUIT 2

#define ACTIVE 1
#define LEFT 2

typedef struct _node {
   int w;
   struct _node *next;
} node;

typedef struct {
   node *front;
   node *back;
} queue;

int M, N, R, REQFROM, REQTYPE, NACTIVE;
int TOTAL[MAX_M],
    AVAILABLE[MAX_M],
    ALLOCATION[MAX_N][MAX_M],
    REQUEST[MAX_N][MAX_M],
    RELEASE[MAX_N][MAX_M],
    STATUS[MAX_N];

queue RQ = (queue){NULL, NULL};

pthread_t TID[MAX_N], HTID;
pthread_mutex_t SMTX = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t RMTX = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t AMTX = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t WMTX[MAX_N];

pthread_cond_t SCND = PTHREAD_COND_INITIALIZER;
pthread_cond_t WCND[MAX_N];
pthread_cond_t ACND = PTHREAD_COND_INITIALIZER;

int vectorleq ( int VEC1[], int VEC2[], int m )
{
   int j;

   for (j=0; j<m; ++j) if (VEC1[j] > VEC2[j]) return 0;
   return 1;
}

void vectoradd ( int VEC1[], int VEC2[], int m )
{
   int j;

   for (j=0; j<m; ++j) VEC1[j] += VEC2[j];
}

void vectorsub ( int VEC1[], int VEC2[], int m )
{
   int j;

   for (j=0; j<m; ++j) VEC1[j] -= VEC2[j];
}

void vectorclear ( int VEC[], int m )
{
   int j;

   for (j=0; j<m; ++j) VEC[j] = 0;
}

void vectorcopy ( int DST[], int SRC[], int m )
{
   int j;

   for (j=0; j<m; ++j) DST[j] = SRC[j];
}

void printvector ( int VEC[], int m )
{
   int i;

   printf("[ %2d", VEC[0]);
   for (i=1; i<m; ++i) printf(", %2d", VEC[i]);
   printf(" ]\n");
}

int emptyqueue ( queue Q )
{
   return ( (Q.front == NULL) && (Q.back == NULL) );
}

queue enqueue ( queue Q, int w )
{
   node *p;

   p = (node *)malloc(sizeof(node));
   p -> w = w;
   p -> next = NULL;
   if (emptyqueue(Q)) { Q.front = Q.back = p; }
   else {
      Q.back -> next = p;
      Q.back = p;
   }
   return Q;
}

void printqueue ( queue Q )
{
   node *p;
   int firsttime = 1;

   printf("(");
   p = Q.front;
   while (p) {
      if (firsttime) { firsttime = 0; } else { printf(","); }
      printf(" %2d", p -> w);
      p = p -> next;
   }
   printf(" )\n");
}

void allocreleased ( ) ;
