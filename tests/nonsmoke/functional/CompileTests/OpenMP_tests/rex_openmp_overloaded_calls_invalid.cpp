// p3c can't choose the function for these calls.

long over(double);
int number = 1;
#if defined(TEMPLATE)
template <class Number> int over(Number);
#elif defined(ONLY_TEMPLATES)
template <class Number> int over(Number, int);
template <class Number> int over(Number *, int);
#elif defined(BUILT_IN)
template <class Number> struct Over {
  Number number;
  operator Number() const;
};
template <class Number>
Number operator-(const Over<Number> &, const Over<Number> &);
Over<int> one = {1};
#endif

int main() {
#if defined(ONLY_TEMPLATES)
#pragma omp parallel if (over(&number, 2))
#elif defined(BUILT_IN)
#pragma omp parallel if (one - one)
#else
#pragma omp parallel if (over(1))
#endif
  ;
}
