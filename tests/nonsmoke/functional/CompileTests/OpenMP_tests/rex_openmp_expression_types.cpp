struct Base {};
struct Derived : Base {};
enum Shade { dark, light };
using Predicate = int (*)(long);
using Function = double(int);
extern Function scale;
extern Predicate matches;

void conditionalExpressions(bool flag, int *pointer, const int *constant,
                            volatile int *changing, void *address, Base *base,
                            const Derived *derived, short small, Shade shade) {
  int array[4];
  int *const fixed = array;
  (void)(flag ? pointer : 0);
#pragma omp parallel if(flag ? pointer : 0)
  ;
  (void)(flag ? pointer : 0);
#pragma acc parallel if(flag ? pointer : 0)
  ;
  (void)(flag ? 0 : constant);
#pragma omp parallel if(flag ? 0 : constant)
  ;
  (void)(flag ? 0 : constant);
#pragma acc parallel if(flag ? 0 : constant)
  ;
  (void)(flag ? pointer : constant);
#pragma omp parallel if(flag ? pointer : constant)
  ;
  (void)(flag ? pointer : constant);
#pragma acc parallel if(flag ? pointer : constant)
  ;
  (void)(flag ? changing : constant);
#pragma omp parallel if(flag ? changing : constant)
  ;
  (void)(flag ? changing : constant);
#pragma acc parallel if(flag ? changing : constant)
  ;
  (void)(flag ? address : constant);
#pragma omp parallel if(flag ? address : constant)
  ;
  (void)(flag ? address : constant);
#pragma acc parallel if(flag ? address : constant)
  ;
  (void)(flag ? array : pointer);
#pragma omp parallel if(flag ? array : pointer)
  ;
  (void)(flag ? array : pointer);
#pragma acc parallel if(flag ? array : pointer)
  ;
  (void)(flag ? fixed : pointer);
#pragma omp parallel if(flag ? fixed : pointer)
  ;
  (void)(flag ? fixed : pointer);
#pragma acc parallel if(flag ? fixed : pointer)
  ;
  (void)(flag ? array : 0);
#pragma omp parallel if(flag ? array : 0)
  ;
  (void)(flag ? array : 0);
#pragma acc parallel if(flag ? array : 0)
  ;
  (void)(flag ? base : derived);
#pragma omp parallel if(flag ? base : derived)
  ;
  (void)(flag ? base : derived);
#pragma acc parallel if(flag ? base : derived)
  ;
  (void)(flag ? derived : base);
#pragma omp parallel if(flag ? derived : base)
  ;
  (void)(flag ? derived : base);
#pragma acc parallel if(flag ? derived : base)
  ;
  (void)(flag ? matches : 0);
#pragma omp parallel if(flag ? matches : 0)
  ;
  (void)(flag ? matches : 0);
#pragma acc parallel if(flag ? matches : 0)
  ;
  (void)(flag ? shade : light);
#pragma omp parallel if(flag ? shade : light)
  ;
  (void)(flag ? shade : light);
#pragma acc parallel if(flag ? shade : light)
  ;
  (void)(flag ? small : small);
#pragma omp parallel if(flag ? small : small)
  ;
  (void)(flag ? small : small);
#pragma acc parallel if(flag ? small : small)
  ;
  (void)(flag ? small : 1);
#pragma omp parallel if(flag ? small : 1)
  ;
  (void)(flag ? small : 1);
#pragma acc parallel if(flag ? small : 1)
  ;
  (void)(flag ? 1 : scale(small));
#pragma omp parallel if(flag ? 1 : scale(small))
  ;
  (void)(flag ? 1 : scale(small));
#pragma acc parallel if(flag ? 1 : scale(small))
  ;
}

void calls(Predicate predicate, Predicate *table, int number) {
  Predicate &reference = predicate;
  (void)(predicate(number));
#pragma omp parallel if(predicate(number))
  ;
  (void)(predicate(number));
#pragma acc parallel if(predicate(number))
  ;
  (void)(reference(number));
#pragma omp parallel if(reference(number))
  ;
  (void)(reference(number));
#pragma acc parallel if(reference(number))
  ;
  (void)(matches(1));
#pragma omp parallel if(matches(1))
  ;
  (void)(matches(1));
#pragma acc parallel if(matches(1))
  ;
  (void)(scale(number));
#pragma omp parallel if(scale(number))
  ;
  (void)(scale(number));
#pragma acc parallel if(scale(number))
  ;
  (void)(table[number](2));
#pragma omp parallel if(table[number](2))
  ;
  (void)(table[number](2));
#pragma acc parallel if(table[number](2))
  ;
  (void)((*predicate)(3));
#pragma omp parallel if((*predicate)(3))
  ;
  (void)((*predicate)(3));
#pragma acc parallel if((*predicate)(3))
  ;
}

int ready();
void functionNames(bool flag) {
  (void)(ready && flag);
#pragma omp parallel if(ready && flag)
  ;
  (void)(ready && flag);
#pragma acc parallel if(ready && flag)
  ;
  (void)(!ready);
#pragma omp parallel if(!ready)
  ;
  (void)(!ready);
#pragma acc parallel if(!ready)
  ;
  (void)(flag ? ready : 0);
#pragma omp parallel if(flag ? ready : 0)
  ;
  (void)(flag ? ready : 0);
#pragma acc parallel if(flag ? ready : 0)
  ;
  (void)((*ready)());
#pragma omp parallel if((*ready)())
  ;
  (void)((*ready)());
#pragma acc parallel if((*ready)())
  ;
  (void)(+ready);
#pragma omp parallel if(+ready)
  ;
  (void)(+ready);
#pragma acc parallel if(+ready)
  ;
}

void subscripts(int *pointer, int number) {
  const double array[4] = {0, 1, 2, 3};
  (void)(array[number]);
#pragma omp parallel if(array[number])
  ;
  (void)(array[number]);
#pragma acc parallel if(array[number])
  ;
  (void)(number[array]);
#pragma omp parallel if(number[array])
  ;
  (void)(number[array]);
#pragma acc parallel if(number[array])
  ;
  (void)(number[pointer] + 1);
#pragma omp parallel if(number[pointer] + 1)
  ;
  (void)(number[pointer] + 1);
#pragma acc parallel if(number[pointer] + 1)
  ;
  (void)(+pointer);
#pragma omp parallel if(+pointer)
  ;
  (void)(+pointer);
#pragma acc parallel if(+pointer)
  ;
  (void)(+array);
#pragma omp parallel if(+array)
  ;
  (void)(+array);
#pragma acc parallel if(+array)
  ;
}
