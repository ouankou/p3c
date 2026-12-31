// p3c can't choose the function for these calls.

long over(double);
#if defined(TEMPLATE)
template <class Number> int over(Number);
#elif defined(DEPENDENT)
int over(int);
#elif defined(ONLY_TEMPLATES)
template <class Number> int over(Number, int);
#endif

template <class Number> void region(Number number) {
#if defined(DEPENDENT)
#pragma omp parallel if (over(number))
#elif defined(ONLY_TEMPLATES)
#pragma omp parallel if (over(1, 2))
#else
#pragma omp parallel if (over(1))
#endif
  ;
}

int main() { region(1); }
