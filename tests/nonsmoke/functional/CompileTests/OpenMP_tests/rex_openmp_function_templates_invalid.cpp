// C++ chooses an instance of a template for each of these expressions, or the
// compiler decides. p3c can't tell, and must not choose another function.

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

#elif defined(VECTOR)
// Clang converts vectors of the same size, and GCC doesn't.
typedef int Whole __attribute__((vector_size(16)));
typedef float Real __attribute__((vector_size(16)));
long over(Whole);
int over(...);
Real numbers;
#define EXPRESSION over(numbers)
#endif

int main() {
#pragma omp parallel if (EXPRESSION)
  ;
}
