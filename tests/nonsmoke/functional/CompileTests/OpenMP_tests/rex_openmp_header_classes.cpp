#include "rex_openmp_header_classes.h"
namespace header_classes {
struct Own {
  Own();
  Own(int);
  Own(const Own &);
};
struct Moved : Own {};
struct Local : lib::Base {
  using lib::Base::Base;
};
long operator+(Own &&, int);
int operator-(Own, int);
int operator-(Own &&, long);
wchar_t operator^(lib::Value, Local);
void types(lib::Value v, lib::Box<int> box, lib::Source source,
           lib::Derived derived, Own own, Moved moved, const Moved fixed,
           int i) {
  // Of a header, the AST has only the functions that the program calls.
  (void)(v << 1);
  (void)(v + 0);
  (void)(v - 1);
  (void)(v * 1);
  (void)(v / derived);
  (void)(v % "");
  (void)(v % 1);
  (void)(v & 1);
  (void)(v | "");
  (void)Local(1);
  (void)(v << 1);
#pragma omp parallel if (v << 1)
  ;
  (void)(v << 1);
#pragma acc parallel if (v << 1)
  ;
  (void)(v << source);
#pragma omp parallel if (v << source)
  ;
  (void)(v << source);
#pragma acc parallel if (v << source)
  ;
  (void)(v + 0);
#pragma omp parallel if (v + 0)
  ;
  (void)(v + 0);
#pragma acc parallel if (v + 0)
  ;
  (void)(v - 1);
#pragma omp parallel if (v - 1)
  ;
  (void)(v - 1);
#pragma acc parallel if (v - 1)
  ;
  (void)(v - i);
#pragma omp parallel if (v - i)
  ;
  (void)(v - i);
#pragma acc parallel if (v - i)
  ;
  (void)(v * 1);
#pragma omp parallel if (v * 1)
  ;
  (void)(v * 1);
#pragma acc parallel if (v * 1)
  ;
  (void)(v * derived);
#pragma omp parallel if (v * derived)
  ;
  (void)(v * derived);
#pragma acc parallel if (v * derived)
  ;
  (void)(v / 1);
#pragma omp parallel if (v / 1)
  ;
  (void)(v / 1);
#pragma acc parallel if (v / 1)
  ;
  (void)(v / derived);
#pragma omp parallel if (v / derived)
  ;
  (void)(v / derived);
#pragma acc parallel if (v / derived)
  ;
  (void)(v % "a");
#pragma omp parallel if (v % "a")
  ;
  (void)(v % "a");
#pragma acc parallel if (v % "a")
  ;
  (void)(v % 1);
#pragma omp parallel if (v % 1)
  ;
  (void)(v % 1);
#pragma acc parallel if (v % 1)
  ;
  (void)(v % source);
#pragma omp parallel if (v % source)
  ;
  (void)(v % source);
#pragma acc parallel if (v % source)
  ;
  (void)(v & 1);
#pragma omp parallel if (v & 1)
  ;
  (void)(v & 1);
#pragma acc parallel if (v & 1)
  ;
  (void)(v & i);
#pragma omp parallel if (v & i)
  ;
  (void)(v & i);
#pragma acc parallel if (v & i)
  ;
  (void)(v & box);
#pragma omp parallel if (v & box)
  ;
  (void)(v & box);
#pragma acc parallel if (v & box)
  ;
  (void)(v | "a");
#pragma omp parallel if (v | "a")
  ;
  (void)(v | "a");
#pragma acc parallel if (v | "a")
  ;
  (void)(v ^ 1);
#pragma omp parallel if (v ^ 1)
  ;
  (void)(v ^ 1);
#pragma acc parallel if (v ^ 1)
  ;
  (void)(box + 1);
#pragma omp parallel if (box + 1)
  ;
  (void)(box + 1);
#pragma acc parallel if (box + 1)
  ;
  (void)(box * i);
#pragma omp parallel if (box * i)
  ;
  (void)(box * i);
#pragma acc parallel if (box * i)
  ;
  (void)(derived + 1);
#pragma omp parallel if (derived + 1)
  ;
  (void)(derived + 1);
#pragma acc parallel if (derived + 1)
  ;
  (void)(source + 1);
#pragma omp parallel if (source + 1)
  ;
  (void)(source + 1);
#pragma acc parallel if (source + 1)
  ;
  (void)(i + source);
#pragma omp parallel if (i + source)
  ;
  (void)(i + source);
#pragma acc parallel if (i + source)
  ;
  (void)(own - 1);
#pragma omp parallel if (own - 1)
  ;
  (void)(own - 1);
#pragma acc parallel if (own - 1)
  ;
  (void)(moved - 1);
#pragma omp parallel if (moved - 1)
  ;
  (void)(moved - 1);
#pragma acc parallel if (moved - 1)
  ;
  (void)(fixed - 1);
#pragma omp parallel if (fixed - 1)
  ;
  (void)(fixed - 1);
#pragma acc parallel if (fixed - 1)
  ;
  (void)(own - 1L);
#pragma omp parallel if (own - 1L)
  ;
  (void)(own - 1L);
#pragma acc parallel if (own - 1L)
  ;
}
} // namespace header_classes
