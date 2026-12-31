// C++ chooses an instance of a template for each of these expressions. p3c
// doesn't know the instance, and must not choose another function.

#if defined(REFERENCE)
long over(const int &);
template <class Number> int over(const Number &&);
#define EXPRESSION over(1)

#elif defined(CLASS_ARGUMENT)
template <int size> struct Count {};
struct Threads : Count<4> {
  operator long() const;
} threads;
long over(long);
template <int size> int over(const Count<size> &);
#define EXPRESSION over(threads)

#elif defined(EXCEPTION_SPECIFICATION)
void quiet() noexcept;
long over(void (*)());
template <bool is_quiet> int over(void (*)() noexcept(is_quiet));
#define EXPRESSION over(quiet)

#elif defined(BIT_INTEGER)
_BitInt(12) number;
long over(void *);
template <int size> int over(_BitInt(size) *);
#define EXPRESSION over(&number)

#elif defined(TYPE_TRANSFORM)
long over(int, long);
template <class Number> int over(Number, __remove_const(Number));
#define EXPRESSION over(1, 1)

#elif defined(CALL_OPERATOR)
struct Set {
  long operator()(long) const;
  template <class Number> int operator()(Number *) const;
  template <class Number> int operator()(Number) const;
} over;
#define EXPRESSION over(1)

#elif defined(OPERATOR)
struct Set {
  long operator+(long) const;
} set;
template <class Number> int operator+(const Set &, Number);
#define EXPRESSION set + 1

#elif defined(CONSTRUCTOR)
struct Any {
  template <class Number> Any(Number);
};
long over(Any);
int over(...);
#define EXPRESSION over(1)

#elif defined(CONVERSION)
struct Any {
  operator double() const;
  template <class Number> operator Number *() const;
} any;
long over(const int *);
int over(...);
#define EXPRESSION over(any)
#endif

int main() {
#pragma omp parallel if (EXPRESSION)
  ;
}
