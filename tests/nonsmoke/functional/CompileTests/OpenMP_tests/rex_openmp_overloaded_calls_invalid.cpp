// p3c can't choose the function for these calls.

long over(double);
#if defined(TEMPLATE)
template <class Number> int over(Number);
#elif defined(ONLY_TEMPLATES)
template <class Number> int over(Number, int);
#endif

int main() {
#if defined(ONLY_TEMPLATES)
#pragma omp parallel if (over(1, 2))
#else
#pragma omp parallel if (over(1))
#endif
  ;
}
