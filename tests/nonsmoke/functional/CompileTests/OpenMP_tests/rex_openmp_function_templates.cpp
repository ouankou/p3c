// Ordinary functions next to function templates. p3c deduces enough to see that
// no instance of the templates takes the arguments, or that none is better.
template <typename Number> struct Id {
  typedef Number type;
};
template <typename Number> using Same = typename Id<Number>::type;
template <typename Number, int size> struct Box {
  Number value;
};
template <int size> struct Count {};
struct Threads : Count<4> {};
struct Unit {
  int count;
  int next(int);
};
struct Other {};

// An ordinary function is chosen if an instance is only equally good.
int equal(int);
template <typename Number> long equal(Number);
int equal_reference(const int &);
template <typename Number> long equal_reference(const Number &);
int equal_pointer(int *);
template <typename Number> long equal_pointer(Number *);
int equal_box(const Box<int, 2> &);
template <typename Number, int size>
long equal_box(const Box<Number, size> &);

// The arguments don't have the form of the parameters.
int pointer(long);
template <typename Number> long pointer(Number *);
int box(Other);
template <typename Number, int size> long box(Box<Number, size>);
template <int size> long box(const Count<size> &);
template <template <typename> class Any, typename Number>
long box(const Any<Number> &);
int same_twice(double, double);
template <typename Number> long same_twice(Number, Number);
int two_of_them(Box<double, 2>);
template <typename Number> long two_of_them(Box<Number, 3>);
int array(const void *);
template <int size> long array(int (&)[size]);
template <typename Number> long array(Number (&&)[3]);
int member(const void *, int);
template <typename Number> long member(Number Unit::*, int);
template <typename Class> long member(int Class::*, int);
int function(long, int);
template <typename Number> long function(Number (*)(Number, Number), int);

// The arguments don't determine the parameters.
int undetermined(double);
template <typename Number> long undetermined(int);
int depends(double);
template <typename Number> long depends(typename Id<Number>::type);
template <typename Number> long depends(Same<Number>, int = 0);
template <int size> long depends(const char (*)[size], int = 0);
int empty_list(double);
template <typename... Numbers> long empty_list(Numbers..., char *);

// A reference can't refer to the argument, or not as well.
int lvalue(double);
template <typename Number> long lvalue(Number &);
int rvalue(const int &);
template <typename Number> long rvalue(const Number &&);
int qualified(int);
template <typename Number> long qualified(volatile Number *);
int forwarded(int &&);
template <typename Number> long forwarded(Number &&);

// Whether a function throws nothing is a part of its type.
void loud();
void quiet() noexcept;
int throwing(void (*)());
template <bool is_quiet> long throwing(void (*)() noexcept(is_quiet));

// A _BitInt has its own width, and the compiler can transform a type.
_BitInt(12) small = 3;
int bits(long);
template <int size> long bits(_BitInt(size) *);
template <int size> long bits(unsigned _BitInt(size));
int equal_bits(_BitInt(12));
template <int size> long equal_bits(_BitInt(size));
int transformed(int, int);
template <typename Number> long transformed(Number, __remove_const(Number));
int undetermined(void (*)());
template <typename Number>
long undetermined(void (*)() noexcept(sizeof(Number) > 1));

struct Set {
  int at(int) const;
  template <typename Number> long at(Number) const;
  int only_mutable(double) const;
  template <typename Number> long only_mutable(Number);
  int any(...);
  template <typename Number> long any(Number *);
  int operator()(int) const;
  template <typename Number> long operator()(Number) const;
  int operator[](double) const;
  template <typename Number> long operator[](Number *) const;
  int operator+(int) const;
  template <typename Number> long operator+(Number *) const;
};
struct Vector {
  int size;
};
int operator*(const Vector &, double);
template <typename Number> long operator*(const Vector &, Number *);
template <typename Number> long operator*(const Box<Number, 2> &, double);
int operator-(const Vector &);
template <typename Number> long operator-(const Box<Number, 2> &);
int operator==(const Vector &, const Vector &);
template <typename Number> long operator==(const Vector &, const Number &);

// Constructors and conversion functions that are templates
struct FromAny {
  template <typename Number> FromAny(Number);
};
struct FromPointer {
  template <typename Number> FromPointer(const Number *);
};
struct FromBox {
  FromBox(long);
  template <typename Number, int size> FromBox(const Box<Number, size> &);
};
struct Explicit {
  template <typename Number> explicit Explicit(Number);
};
struct ToPointer {
  operator long() const;
  template <typename Number> operator Number *() const;
};
int convert(long);
double convert(FromAny);
int convert_pointer(FromPointer);
double convert_pointer(long);
int convert_box(FromBox);
double convert_box(const char *);
int convert_never(Explicit);
double convert_never(long);
int convert_object(double);
double convert_object(Vector);
int convert_only(FromAny);

int run(int n, long l, double x, int *p, const int *q, int (&three)[3],
        Box<int, 2> two, const Box<int, 2> constant, Threads threads,
        Other other, Set set, const Set fixed, Vector v, ToPointer to) {
(void)(equal(n) > 0);
#pragma omp parallel if(equal(n) > 0)
;
(void)(equal(n) > 0);
#pragma acc parallel if(equal(n) > 0)
;
(void)(equal(1) > 0);
#pragma omp parallel if(equal(1) > 0)
;
(void)(equal(1) > 0);
#pragma acc parallel if(equal(1) > 0)
;
(void)(equal_reference(n) > 0);
#pragma omp parallel if(equal_reference(n) > 0)
;
(void)(equal_reference(n) > 0);
#pragma acc parallel if(equal_reference(n) > 0)
;
(void)(equal_reference(1) > 0);
#pragma omp parallel if(equal_reference(1) > 0)
;
(void)(equal_reference(1) > 0);
#pragma acc parallel if(equal_reference(1) > 0)
;
(void)(equal_pointer(p) > 0);
#pragma omp parallel if(equal_pointer(p) > 0)
;
(void)(equal_pointer(p) > 0);
#pragma acc parallel if(equal_pointer(p) > 0)
;
(void)(equal_box(two) > 0);
#pragma omp parallel if(equal_box(two) > 0)
;
(void)(equal_box(two) > 0);
#pragma acc parallel if(equal_box(two) > 0)
;
(void)(equal_box(constant) > 0);
#pragma omp parallel if(equal_box(constant) > 0)
;
(void)(equal_box(constant) > 0);
#pragma acc parallel if(equal_box(constant) > 0)
;
(void)(pointer(n) > 0);
#pragma omp parallel if(pointer(n) > 0)
;
(void)(pointer(n) > 0);
#pragma acc parallel if(pointer(n) > 0)
;
(void)(pointer(x) > 0);
#pragma omp parallel if(pointer(x) > 0)
;
(void)(pointer(x) > 0);
#pragma acc parallel if(pointer(x) > 0)
;
(void)(box(other) > 0);
#pragma omp parallel if(box(other) > 0)
;
(void)(box(other) > 0);
#pragma acc parallel if(box(other) > 0)
;
(void)(same_twice(n, x) > 0);
#pragma omp parallel if(same_twice(n, x) > 0)
;
(void)(same_twice(n, x) > 0);
#pragma acc parallel if(same_twice(n, x) > 0)
;
(void)(array(p) > 0);
#pragma omp parallel if(array(p) > 0)
;
(void)(array(p) > 0);
#pragma acc parallel if(array(p) > 0)
;
(void)(array("text") > 0);
#pragma omp parallel if(array("text") > 0)
;
(void)(array("text") > 0);
#pragma acc parallel if(array("text") > 0)
;
(void)(member(p, 1) > 0);
#pragma omp parallel if(member(p, 1) > 0)
;
(void)(member(p, 1) > 0);
#pragma acc parallel if(member(p, 1) > 0)
;
(void)(function(l, 1) > 0);
#pragma omp parallel if(function(l, 1) > 0)
;
(void)(function(l, 1) > 0);
#pragma acc parallel if(function(l, 1) > 0)
;
(void)(undetermined(n) > 0);
#pragma omp parallel if(undetermined(n) > 0)
;
(void)(undetermined(n) > 0);
#pragma acc parallel if(undetermined(n) > 0)
;
(void)(depends(n) > 0);
#pragma omp parallel if(depends(n) > 0)
;
(void)(depends(n) > 0);
#pragma acc parallel if(depends(n) > 0)
;
(void)(depends(x) > 0);
#pragma omp parallel if(depends(x) > 0)
;
(void)(depends(x) > 0);
#pragma acc parallel if(depends(x) > 0)
;
(void)(empty_list(x) > 0);
#pragma omp parallel if(empty_list(x) > 0)
;
(void)(empty_list(x) > 0);
#pragma acc parallel if(empty_list(x) > 0)
;
(void)(empty_list(1) > 0);
#pragma omp parallel if(empty_list(1) > 0)
;
(void)(empty_list(1) > 0);
#pragma acc parallel if(empty_list(1) > 0)
;
(void)(lvalue(1) > 0);
#pragma omp parallel if(lvalue(1) > 0)
;
(void)(lvalue(1) > 0);
#pragma acc parallel if(lvalue(1) > 0)
;
(void)(lvalue(n + 1) > 0);
#pragma omp parallel if(lvalue(n + 1) > 0)
;
(void)(lvalue(n + 1) > 0);
#pragma acc parallel if(lvalue(n + 1) > 0)
;
(void)(rvalue(n) > 0);
#pragma omp parallel if(rvalue(n) > 0)
;
(void)(rvalue(n) > 0);
#pragma acc parallel if(rvalue(n) > 0)
;
(void)(qualified(n) > 0);
#pragma omp parallel if(qualified(n) > 0)
;
(void)(qualified(n) > 0);
#pragma acc parallel if(qualified(n) > 0)
;
(void)(forwarded(1) > 0);
#pragma omp parallel if(forwarded(1) > 0)
;
(void)(forwarded(1) > 0);
#pragma acc parallel if(forwarded(1) > 0)
;
(void)(forwarded(n + 1) > 0);
#pragma omp parallel if(forwarded(n + 1) > 0)
;
(void)(forwarded(n + 1) > 0);
#pragma acc parallel if(forwarded(n + 1) > 0)
;
(void)(set.at(n) > 0);
#pragma omp parallel if(set.at(n) > 0)
;
(void)(set.at(n) > 0);
#pragma acc parallel if(set.at(n) > 0)
;
(void)(fixed.at(1) > 0);
#pragma omp parallel if(fixed.at(1) > 0)
;
(void)(fixed.at(1) > 0);
#pragma acc parallel if(fixed.at(1) > 0)
;
(void)(fixed.only_mutable(n) > 0);
#pragma omp parallel if(fixed.only_mutable(n) > 0)
;
(void)(fixed.only_mutable(n) > 0);
#pragma acc parallel if(fixed.only_mutable(n) > 0)
;
(void)(set.any(n) > 0);
#pragma omp parallel if(set.any(n) > 0)
;
(void)(set.any(n) > 0);
#pragma acc parallel if(set.any(n) > 0)
;
(void)(set.any(x) > 0);
#pragma omp parallel if(set.any(x) > 0)
;
(void)(set.any(x) > 0);
#pragma acc parallel if(set.any(x) > 0)
;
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
(void)(convert(n) > 0);
#pragma omp parallel if(convert(n) > 0)
;
(void)(convert(n) > 0);
#pragma acc parallel if(convert(n) > 0)
;
(void)(convert(l) > 0);
#pragma omp parallel if(convert(l) > 0)
;
(void)(convert(l) > 0);
#pragma acc parallel if(convert(l) > 0)
;
(void)(convert_pointer(q) > 0);
#pragma omp parallel if(convert_pointer(q) > 0)
;
(void)(convert_pointer(q) > 0);
#pragma acc parallel if(convert_pointer(q) > 0)
;
(void)(convert_pointer(n) > 0);
#pragma omp parallel if(convert_pointer(n) > 0)
;
(void)(convert_pointer(n) > 0);
#pragma acc parallel if(convert_pointer(n) > 0)
;
(void)(convert_box(n) > 0);
#pragma omp parallel if(convert_box(n) > 0)
;
(void)(convert_box(n) > 0);
#pragma acc parallel if(convert_box(n) > 0)
;
(void)(convert_box("text") > 0);
#pragma omp parallel if(convert_box("text") > 0)
;
(void)(convert_box("text") > 0);
#pragma acc parallel if(convert_box("text") > 0)
;
(void)(convert_never(n) > 0);
#pragma omp parallel if(convert_never(n) > 0)
;
(void)(convert_never(n) > 0);
#pragma acc parallel if(convert_never(n) > 0)
;
(void)(convert_object(to) > 0);
#pragma omp parallel if(convert_object(to) > 0)
;
(void)(convert_object(to) > 0);
#pragma acc parallel if(convert_object(to) > 0)
;
(void)(convert_object(v) > 0);
#pragma omp parallel if(convert_object(v) > 0)
;
(void)(convert_object(v) > 0);
#pragma acc parallel if(convert_object(v) > 0)
;
(void)(convert_only(n) > 0);
#pragma omp parallel if(convert_only(n) > 0)
;
(void)(convert_only(n) > 0);
#pragma acc parallel if(convert_only(n) > 0)
;
  (void)(throwing(loud) > 0);
#pragma omp parallel if (throwing(loud) > 0)
  ;
  (void)(throwing(loud) > 0);
#pragma acc parallel if (throwing(loud) > 0)
  ;
  (void)(undetermined(loud) > 0);
#pragma omp parallel if (undetermined(loud) > 0)
  ;
  (void)(undetermined(loud) > 0);
#pragma acc parallel if (undetermined(loud) > 0)
  ;
  (void)(undetermined(quiet) > 0);
#pragma omp parallel if (undetermined(quiet) > 0)
  ;
  (void)(undetermined(quiet) > 0);
#pragma acc parallel if (undetermined(quiet) > 0)
  ;
  (void)(bits(n) > 0);
#pragma omp parallel if (bits(n) > 0)
  ;
  (void)(bits(n) > 0);
#pragma acc parallel if (bits(n) > 0)
  ;
  (void)(bits(small) > 0);
#pragma omp parallel if (bits(small) > 0)
  ;
  (void)(bits(small) > 0);
#pragma acc parallel if (bits(small) > 0)
  ;
  (void)(equal_bits(small) > 0);
#pragma omp parallel if (equal_bits(small) > 0)
  ;
  (void)(equal_bits(small) > 0);
#pragma acc parallel if (equal_bits(small) > 0)
  ;
  (void)(transformed(n, n) > 0);
#pragma omp parallel if (transformed(n, n) > 0)
  ;
  (void)(transformed(n, n) > 0);
#pragma acc parallel if (transformed(n, n) > 0)
  ;
  return 0;
}
