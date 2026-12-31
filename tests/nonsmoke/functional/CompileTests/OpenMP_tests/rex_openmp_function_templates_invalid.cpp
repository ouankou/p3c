// C++ chooses an instance of a template for each of these expressions. p3c
// doesn't know the instance, and must not choose another function.

#if defined(CALL_OPERATOR)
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
#endif

int main() {
#pragma omp parallel if (EXPRESSION)
  ;
}
