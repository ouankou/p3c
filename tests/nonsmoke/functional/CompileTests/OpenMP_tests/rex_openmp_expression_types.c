// Types of expressions that differ between C and C++

struct point {
  int x;
};

int twice(int value) { return 2 * value; }
int thrice(int value) { return 3 * value; }

void check(int flag, const int *constant, void *any) {
  int a[3] = {0};
  int b[3] = {0};
  int longer[4] = {0};
  const int fixed[3] = {0};
  int grid[2][3] = {{0}};
  int other[2][3] = {{0}};
  char letter = 'a';
  short small = 1;
  const int limit = 3;
  int number = 4;
  struct point p = {1};
  const struct point q = {2};

  (void)(flag ? a : b);
#pragma omp parallel if(flag ? a : b)
  ;
  (void)(flag ? a : b);
#pragma acc parallel if(flag ? a : b)
  ;
  (void)(flag ? a : longer);
#pragma omp parallel if(flag ? a : longer)
  ;
  (void)(flag ? a : longer);
#pragma acc parallel if(flag ? a : longer)
  ;
  (void)(flag ? a : fixed);
#pragma omp parallel if(flag ? a : fixed)
  ;
  (void)(flag ? a : fixed);
#pragma acc parallel if(flag ? a : fixed)
  ;
  (void)(flag ? fixed : fixed);
#pragma omp parallel if(flag ? fixed : fixed)
  ;
  (void)(flag ? fixed : fixed);
#pragma acc parallel if(flag ? fixed : fixed)
  ;
  (void)(flag ? grid : other);
#pragma omp parallel if(flag ? grid : other)
  ;
  (void)(flag ? grid : other);
#pragma acc parallel if(flag ? grid : other)
  ;
  (void)(flag ? grid[0] : a);
#pragma omp parallel if(flag ? grid[0] : a)
  ;
  (void)(flag ? grid[0] : a);
#pragma acc parallel if(flag ? grid[0] : a)
  ;
  (void)(flag ? twice : thrice);
#pragma omp parallel if(flag ? twice : thrice)
  ;
  (void)(flag ? twice : thrice);
#pragma acc parallel if(flag ? twice : thrice)
  ;
  (void)(flag ? twice : &thrice);
#pragma omp parallel if(flag ? twice : &thrice)
  ;
  (void)(flag ? twice : &thrice);
#pragma acc parallel if(flag ? twice : &thrice)
  ;
  (void)(flag ? a : constant);
#pragma omp parallel if(flag ? a : constant)
  ;
  (void)(flag ? a : constant);
#pragma acc parallel if(flag ? a : constant)
  ;
  (void)(flag ? a : any);
#pragma omp parallel if(flag ? a : any)
  ;
  (void)(flag ? a : any);
#pragma acc parallel if(flag ? a : any)
  ;
  (void)(flag ? a : 0);
#pragma omp parallel if(flag ? a : 0)
  ;
  (void)(flag ? a : 0);
#pragma acc parallel if(flag ? a : 0)
  ;
  (void)(flag ? letter : letter);
#pragma omp parallel if(flag ? letter : letter)
  ;
  (void)(flag ? letter : letter);
#pragma acc parallel if(flag ? letter : letter)
  ;
  (void)(flag ? small : small);
#pragma omp parallel if(flag ? small : small)
  ;
  (void)(flag ? small : small);
#pragma acc parallel if(flag ? small : small)
  ;
  (void)(flag ? limit : limit);
#pragma omp parallel if(flag ? limit : limit)
  ;
  (void)(flag ? limit : limit);
#pragma acc parallel if(flag ? limit : limit)
  ;
  (void)(flag ? limit : number);
#pragma omp parallel if(flag ? limit : number)
  ;
  (void)(flag ? limit : number);
#pragma acc parallel if(flag ? limit : number)
  ;
  (void)((flag ? p : q).x);
#pragma omp parallel if((flag ? p : q).x)
  ;
  (void)((flag ? p : q).x);
#pragma acc parallel if((flag ? p : q).x)
  ;
  (void)((flag ? q : q).x);
#pragma omp parallel if((flag ? q : q).x)
  ;
  (void)((flag ? q : q).x);
#pragma acc parallel if((flag ? q : q).x)
  ;
  (void)(*(flag ? a : b));
#pragma omp parallel if(*(flag ? a : b))
  ;
  (void)(*(flag ? a : b));
#pragma acc parallel if(*(flag ? a : b))
  ;
  (void)((flag ? a : b)[1]);
#pragma omp parallel if((flag ? a : b)[1])
  ;
  (void)((flag ? a : b)[1]);
#pragma acc parallel if((flag ? a : b)[1])
  ;
  (void)((flag ? a : b) + 1);
#pragma omp parallel if((flag ? a : b) + 1)
  ;
  (void)((flag ? a : b) + 1);
#pragma acc parallel if((flag ? a : b) + 1)
  ;
  (void)(number = letter);
#pragma omp parallel if(number = letter)
  ;
  (void)(number = letter);
#pragma acc parallel if(number = letter)
  ;
  (void)(letter = number);
#pragma omp parallel if(letter = number)
  ;
  (void)(letter = number);
#pragma acc parallel if(letter = number)
  ;
  (void)(letter += number);
#pragma omp parallel if(letter += number)
  ;
  (void)(letter += number);
#pragma acc parallel if(letter += number)
  ;
}
