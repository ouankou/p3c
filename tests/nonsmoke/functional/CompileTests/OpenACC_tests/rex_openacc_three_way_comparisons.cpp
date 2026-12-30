// The operator "<=>" in clauses

#include <compare>

struct Version {
  int number;
  std::strong_ordering operator<=>(int other) const;
  std::strong_ordering operator<=>(const Version &other) const;
};
struct Newer : Version {};
enum Mark { low, high };
int operator<=>(Mark, int);
struct Measure {
  friend std::partial_ordering operator<=>(const Measure &, double);
};
struct Real {
  operator float() const;
};

void compare(const Version &version, Newer newer, Mark mark, int size,
             Measure measure, double real, const int *pointer, Real object) {
  (void)(version <=> version == 0);
#pragma acc parallel if(version <=> version == 0)
  ;
  (void)((version <=> 3) < 0);
#pragma acc parallel if((version <=> 3) < 0)
  ;
  (void)(3 <=> version < 0);
#pragma acc parallel if(3 <=> version < 0)
  ;
  (void)(0 < (3 <=> version));
#pragma acc parallel if(0 < (3 <=> version))
  ;
  (void)(newer <=> version >= 0);
#pragma acc parallel if(newer <=> version >= 0)
  ;
  (void)((version <=> newer) != 0);
#pragma acc parallel if((version <=> newer) != 0)
  ;
  (void)(newer <=> newer == 0);
#pragma acc parallel if(newer <=> newer == 0)
  ;
  (void)(mark <=> 2);
#pragma acc parallel if(mark <=> 2)
  ;
  (void)((version <=> size << 1) != 0);
#pragma acc parallel if((version <=> size << 1) != 0)
  ;
  (void)(size + 1 <=> version > 0);
#pragma acc parallel if(size + 1 <=> version > 0)
  ;
  (void)(real <=> measure < 0);
#pragma acc parallel if(real <=> measure < 0)
  ;
  (void)(measure <=> real > 0);
#pragma acc parallel if(measure <=> real > 0)
  ;
  (void)(size <=> 3 < 0);
#pragma acc parallel if(size <=> 3 < 0)
  ;
  (void)((size <=> 2L) != 0);
#pragma acc parallel if((size <=> 2L) != 0)
  ;
  (void)(real <=> 1.5 > 0);
#pragma acc parallel if(real <=> 1.5 > 0)
  ;
  (void)(size <=> real == 0);
#pragma acc parallel if(size <=> real == 0)
  ;
  (void)(mark <=> low == 0);
#pragma acc parallel if(mark <=> low == 0)
  ;
  (void)(pointer <=> &size != 0);
#pragma acc parallel if(pointer <=> &size != 0)
  ;
  (void)(object <=> 2 < 0);
#pragma acc parallel if(object <=> 2 < 0)
  ;
  (void)((real <=> 1.5) == (real <=> 2.5));
#pragma acc parallel if((real <=> 1.5) == (real <=> 2.5))
  ;
  (void)((size <=> 3) == std::strong_ordering::less);
#pragma acc parallel if((size <=> 3) == std::strong_ordering::less)
  ;
}
