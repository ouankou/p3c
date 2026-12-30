// The operator "<=>" of classes in clauses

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

void compare(const Version &version, Newer newer, Mark mark, int size,
             Measure measure, double real) {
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
}
