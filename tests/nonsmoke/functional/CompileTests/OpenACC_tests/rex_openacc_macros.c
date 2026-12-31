#define LIMIT 4
#define TWICE(x) (2 * (x))
#define JOIN(a, b) a##b
#define SUM(first, ...) ((first) + ADD(__VA_ARGS__))
#define ADD(a, b) a + b
#define CLAUSE(kind, ...) kind(__VA_ARGS__)
#define NOTHING

void expressions(int number, int number2) {
  (void)(number > 4);
#pragma acc parallel if(number > LIMIT)
  ;
  (void)((2 * (number)));
#pragma acc parallel NOTHING if(TWICE(number))
  ;
  (void)(number + number2);
#pragma acc parallel CLAUSE(if, number + JOIN(number, 2))
  ;
  (void)(((1) + number + 4));
#pragma acc parallel if(SUM(1, number, LIMIT))
  ;
  (void)(23 > number);
#pragma acc parallel if(__LINE__ > number)
  ;
}
