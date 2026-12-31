// A vector isn't one of its elements when C++ chooses a function.
typedef int Four __attribute__((vector_size(16)));
typedef int Eight __attribute__((vector_size(32)));
typedef float Reals __attribute__((vector_size(16)));
struct Item {
  int count;
};

int by_value(int);
long by_value(Four);
int by_element(Reals);
long by_element(Four);
int by_size(Four);
long by_size(Eight);
int by_pointer(int *);
long by_pointer(Four *);
double by_pointer(void *);
int by_reference(const Four &);
long by_reference(Four &);
int by_class(Item);
long by_class(const Four &);
template <typename Number> int by_template(Number *);
long by_template(Four);

struct ToFour {
  operator Four() const;
};
struct FromFour {
  FromFour(Four);
};
int from_object(Four);
double from_object(...);
int to_object(FromFour);
double to_object(...);

int run(Four v, const Four fixed, Eight w, Reals r, int n, ToFour to) {
  (void)(by_value(v) > 0);
#pragma omp parallel if (by_value(v) > 0)
  ;
  (void)(by_value(v) > 0);
#pragma acc parallel if (by_value(v) > 0)
  ;
  (void)(by_value(n) > 0);
#pragma omp parallel if (by_value(n) > 0)
  ;
  (void)(by_value(n) > 0);
#pragma acc parallel if (by_value(n) > 0)
  ;
  (void)(by_value(v + v) > 0);
#pragma omp parallel if (by_value(v + v) > 0)
  ;
  (void)(by_value(v + v) > 0);
#pragma acc parallel if (by_value(v + v) > 0)
  ;
  (void)(by_value(v * 2) > 0);
#pragma omp parallel if (by_value(v * 2) > 0)
  ;
  (void)(by_value(v * 2) > 0);
#pragma acc parallel if (by_value(v * 2) > 0)
  ;
  (void)(by_value(-v) > 0);
#pragma omp parallel if (by_value(-v) > 0)
  ;
  (void)(by_value(-v) > 0);
#pragma acc parallel if (by_value(-v) > 0)
  ;
  (void)(by_value(~fixed) > 0);
#pragma omp parallel if (by_value(~fixed) > 0)
  ;
  (void)(by_value(~fixed) > 0);
#pragma acc parallel if (by_value(~fixed) > 0)
  ;
  (void)(by_value(v << 1) > 0);
#pragma omp parallel if (by_value(v << 1) > 0)
  ;
  (void)(by_value(v << 1) > 0);
#pragma acc parallel if (by_value(v << 1) > 0)
  ;
  (void)(by_value(n ? v : fixed) > 0);
#pragma omp parallel if (by_value(n ? v : fixed) > 0)
  ;
  (void)(by_value(n ? v : fixed) > 0);
#pragma acc parallel if (by_value(n ? v : fixed) > 0)
  ;
  (void)(by_value(v += fixed) > 0);
#pragma omp parallel if (by_value(v += fixed) > 0)
  ;
  (void)(by_value(v += fixed) > 0);
#pragma acc parallel if (by_value(v += fixed) > 0)
  ;
  (void)(by_value(v = fixed) > 0);
#pragma omp parallel if (by_value(v = fixed) > 0)
  ;
  (void)(by_value(v = fixed) > 0);
#pragma acc parallel if (by_value(v = fixed) > 0)
  ;
  (void)(by_element(v) > 0);
#pragma omp parallel if (by_element(v) > 0)
  ;
  (void)(by_element(v) > 0);
#pragma acc parallel if (by_element(v) > 0)
  ;
  (void)(by_element(r) > 0);
#pragma omp parallel if (by_element(r) > 0)
  ;
  (void)(by_element(r) > 0);
#pragma acc parallel if (by_element(r) > 0)
  ;
  (void)(by_element(r + r) > 0);
#pragma omp parallel if (by_element(r + r) > 0)
  ;
  (void)(by_element(r + r) > 0);
#pragma acc parallel if (by_element(r + r) > 0)
  ;
  (void)(by_size(v) > 0);
#pragma omp parallel if (by_size(v) > 0)
  ;
  (void)(by_size(v) > 0);
#pragma acc parallel if (by_size(v) > 0)
  ;
  (void)(by_size(w) > 0);
#pragma omp parallel if (by_size(w) > 0)
  ;
  (void)(by_size(w) > 0);
#pragma acc parallel if (by_size(w) > 0)
  ;
  (void)(by_pointer(&v) > 0);
#pragma omp parallel if (by_pointer(&v) > 0)
  ;
  (void)(by_pointer(&v) > 0);
#pragma acc parallel if (by_pointer(&v) > 0)
  ;
  (void)(by_pointer(&n) > 0);
#pragma omp parallel if (by_pointer(&n) > 0)
  ;
  (void)(by_pointer(&n) > 0);
#pragma acc parallel if (by_pointer(&n) > 0)
  ;
  (void)(by_reference(v) > 0);
#pragma omp parallel if (by_reference(v) > 0)
  ;
  (void)(by_reference(v) > 0);
#pragma acc parallel if (by_reference(v) > 0)
  ;
  (void)(by_reference(fixed) > 0);
#pragma omp parallel if (by_reference(fixed) > 0)
  ;
  (void)(by_reference(fixed) > 0);
#pragma acc parallel if (by_reference(fixed) > 0)
  ;
  (void)(by_reference(n ? v : fixed) > 0);
#pragma omp parallel if (by_reference(n ? v : fixed) > 0)
  ;
  (void)(by_reference(n ? v : fixed) > 0);
#pragma acc parallel if (by_reference(n ? v : fixed) > 0)
  ;
  (void)(by_reference(v + v) > 0);
#pragma omp parallel if (by_reference(v + v) > 0)
  ;
  (void)(by_reference(v + v) > 0);
#pragma acc parallel if (by_reference(v + v) > 0)
  ;
  (void)(by_reference(v += v) > 0);
#pragma omp parallel if (by_reference(v += v) > 0)
  ;
  (void)(by_reference(v += v) > 0);
#pragma acc parallel if (by_reference(v += v) > 0)
  ;
  (void)(by_class(v) > 0);
#pragma omp parallel if (by_class(v) > 0)
  ;
  (void)(by_class(v) > 0);
#pragma acc parallel if (by_class(v) > 0)
  ;
  (void)(by_template(v) > 0);
#pragma omp parallel if (by_template(v) > 0)
  ;
  (void)(by_template(v) > 0);
#pragma acc parallel if (by_template(v) > 0)
  ;
  (void)(from_object(to) > 0);
#pragma omp parallel if (from_object(to) > 0)
  ;
  (void)(from_object(to) > 0);
#pragma acc parallel if (from_object(to) > 0)
  ;
  (void)(to_object(v) > 0);
#pragma omp parallel if (to_object(v) > 0)
  ;
  (void)(to_object(v) > 0);
#pragma acc parallel if (to_object(v) > 0)
  ;
  return 0;
}
