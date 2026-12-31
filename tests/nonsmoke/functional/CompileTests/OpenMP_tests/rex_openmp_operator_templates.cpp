// Ordinary operators next to templates. p3c deduces enough to see that no
// instance of the templates takes the operands, or that none is better.
template <typename Number, int size> struct Box {
  Number value;
};
template <int size> struct Count {};
template <typename Number> struct Id {
  typedef Number type;
};
struct Set {
  int operator()(int) const;
  template <typename Number> long operator()(Number) const;
  template <typename Number> long operator()(Number *) const;
  template <typename Number, typename... Numbers>
  long operator()(Number *, Numbers...) const;
  int operator()(double, int) const;
  template <typename Number> long operator()(Number, Number) const;
  int operator[](double) const;
  template <typename Number> long operator[](Number *) const;
  int operator+(int) const;
  template <typename Number> long operator+(Number *) const;
  int operator<<(double) const;
  template <typename Number> long operator<<(const Number &);
  int operator<<(Box<int, 2>);
};
struct Vector {
  int size;
};
int operator*(const Vector &, double);
template <typename Number> long operator*(const Vector &, Number *);
template <typename Number> long operator*(const Box<Number, 2> &, double);
int operator/(const Vector &, double);
template <int size> long operator/(const Vector &, const Count<size> &);
template <typename Number>
long operator/(const Vector &, typename Id<Number>::type);
int operator%(const Vector &, int);
template <typename Number> long operator%(const Vector &, Number &);
int operator-(const Vector &);
template <typename Number> long operator-(const Box<Number, 2> &);
int operator==(const Vector &, const Vector &);
template <typename Number> long operator==(const Vector &, const Number &);
int operator^(const Vector &, int);
template <template <typename> class Any, typename Number>
long operator^(const Vector &, const Any<Number> &);

// Constructors and conversion functions that are templates
struct FromPointer {
  template <typename Number> FromPointer(const Number *);
};
struct Explicit {
  template <typename Number> explicit Explicit(Number);
};
struct ToPointer {
  operator long() const;
  template <typename Number> operator Number *() const;
};
int operator|(const Vector &, FromPointer);
double operator|(const Vector &, long);
int operator&(const Vector &, Explicit);
double operator&(const Vector &, long);
int operator&(const Vector &, Vector);

int run(int n, double x, const int *q, Set set, const Set fixed, Vector v,
        Box<int, 2> box, ToPointer to) {
(void)(set(n) > 0);
#pragma omp parallel if(set(n) > 0)
;
(void)(set(n) > 0);
#pragma acc parallel if(set(n) > 0)
;
(void)(fixed(1) > 0);
#pragma omp parallel if(fixed(1) > 0)
;
(void)(fixed(1) > 0);
#pragma acc parallel if(fixed(1) > 0)
;
(void)(set(x, n) > 0);
#pragma omp parallel if(set(x, n) > 0)
;
(void)(set(x, n) > 0);
#pragma acc parallel if(set(x, n) > 0)
;
(void)(set[n] > 0);
#pragma omp parallel if(set[n] > 0)
;
(void)(set[n] > 0);
#pragma acc parallel if(set[n] > 0)
;
(void)(fixed[x] > 0);
#pragma omp parallel if(fixed[x] > 0)
;
(void)(fixed[x] > 0);
#pragma acc parallel if(fixed[x] > 0)
;
(void)(set + n > 0);
#pragma omp parallel if(set + n > 0)
;
(void)(set + n > 0);
#pragma acc parallel if(set + n > 0)
;
(void)(fixed << x > 0);
#pragma omp parallel if(fixed << x > 0)
;
(void)(fixed << x > 0);
#pragma acc parallel if(fixed << x > 0)
;
(void)(set << box > 0);
#pragma omp parallel if(set << box > 0)
;
(void)(set << box > 0);
#pragma acc parallel if(set << box > 0)
;
(void)(v * n > 0);
#pragma omp parallel if(v * n > 0)
;
(void)(v * n > 0);
#pragma acc parallel if(v * n > 0)
;
(void)(v * x > 0);
#pragma omp parallel if(v * x > 0)
;
(void)(v * x > 0);
#pragma acc parallel if(v * x > 0)
;
(void)(v / n > 0);
#pragma omp parallel if(v / n > 0)
;
(void)(v / n > 0);
#pragma acc parallel if(v / n > 0)
;
(void)(v / x > 0);
#pragma omp parallel if(v / x > 0)
;
(void)(v / x > 0);
#pragma acc parallel if(v / x > 0)
;
(void)(v % 3 > 0);
#pragma omp parallel if(v % 3 > 0)
;
(void)(v % 3 > 0);
#pragma acc parallel if(v % 3 > 0)
;
(void)(v % (n + 1) > 0);
#pragma omp parallel if(v % (n + 1) > 0)
;
(void)(v % (n + 1) > 0);
#pragma acc parallel if(v % (n + 1) > 0)
;
(void)(-v > 0);
#pragma omp parallel if(-v > 0)
;
(void)(-v > 0);
#pragma acc parallel if(-v > 0)
;
(void)((v == v) > 0);
#pragma omp parallel if((v == v) > 0)
;
(void)((v == v) > 0);
#pragma acc parallel if((v == v) > 0)
;
(void)((v ^ n) > 0);
#pragma omp parallel if((v ^ n) > 0)
;
(void)((v ^ n) > 0);
#pragma acc parallel if((v ^ n) > 0)
;
(void)((v | q) > 0);
#pragma omp parallel if((v | q) > 0)
;
(void)((v | q) > 0);
#pragma acc parallel if((v | q) > 0)
;
(void)((v | n) > 0);
#pragma omp parallel if((v | n) > 0)
;
(void)((v | n) > 0);
#pragma acc parallel if((v | n) > 0)
;
(void)((v & n) > 0);
#pragma omp parallel if((v & n) > 0)
;
(void)((v & n) > 0);
#pragma acc parallel if((v & n) > 0)
;
(void)((v & to) > 0);
#pragma omp parallel if((v & to) > 0)
;
(void)((v & to) > 0);
#pragma acc parallel if((v & to) > 0)
;
(void)((v & v) > 0);
#pragma omp parallel if((v & v) > 0)
;
(void)((v & v) > 0);
#pragma acc parallel if((v & v) > 0)
;
  return 0;
}
