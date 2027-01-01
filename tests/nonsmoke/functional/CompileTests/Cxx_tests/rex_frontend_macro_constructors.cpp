// Macros for the name, the arguments or the whole text of a constructor call

#include <new>

struct rex_own {
  int rex_z;
  rex_own(int rex_a) : rex_z(rex_a) {}
  rex_own(int rex_a, int rex_b) : rex_z(rex_a * rex_b) {}
};
struct rex_pod {
  int rex_y;
  int rex_z;
};

#define REX_NAME rex_own
#define REX_ALIAS REX_NAME
#define REX_CALL rex_own(3)
#define REX_ROUND (3)
#define REX_BRACES {4}
#define REX_LIST 2, 3
#define REX_NEW new rex_own(6)
#define REX_MAKE(T, n) new T(n)
#define REX_FIRST rex_first
#define REX_SECOND rex_second(4)
#define REX_POD rex_pod

struct rex_members {
  rex_own rex_first, rex_second;
  rex_members() : REX_FIRST(3), REX_SECOND {}
};

struct rex_derived : rex_own {
  rex_derived() : REX_NAME(5) {}
};

int rex_take(rex_own *rex_pointer) {
  int rex_z = rex_pointer->rex_z;
  delete rex_pointer;
  return rex_z;
}

int rex_take(rex_pod *rex_pointer) {
  int rex_z = rex_pointer->rex_z;
  delete rex_pointer;
  return rex_z;
}

template <typename T> int rex_dependent(int rex_n) {
  return rex_take(new T(rex_n)) + rex_take(REX_MAKE(T, rex_n));
}

int rex_allocations() {
  if (rex_take(new REX_NAME(3)) != 3 || rex_take(new REX_ALIAS(4)) != 4)
    return 1;
  if (rex_take(new REX_NAME{5}) != 5 || rex_take(new REX_CALL) != 3)
    return 2;
  if (rex_take(new rex_own REX_ROUND) != 3)
    return 4;
  if (rex_take(new rex_own REX_BRACES) != 4)
    return 5;
  if (rex_take(new rex_own(REX_LIST)) != 6 || rex_take(REX_NEW) != 6)
    return 6;
  if (rex_take(REX_MAKE(rex_own, 8)) != 8)
    return 7;
  if (rex_take(new REX_POD{1, 2}) != 2 || rex_take(new REX_POD()) != 0)
    return 8;
  if (rex_dependent<rex_own>(9) != 18)
    return 9;
  alignas(rex_own) char rex_memory[sizeof(rex_own)];
  if ((new (rex_memory) REX_NAME(5))->rex_z != 5)
    return 10;
  return 0;
}

int rex_objects() {
  rex_own rex_a REX_ROUND;
  rex_own rex_b REX_BRACES;
  rex_own rex_c = REX_BRACES;
  rex_own rex_d(REX_LIST);
  REX_NAME rex_e(5), rex_f{6};
  REX_NAME rex_g = REX_NAME(7);
  if (rex_a.rex_z != 3 || rex_b.rex_z != 4 || rex_c.rex_z != 4)
    return 11;
  if (rex_d.rex_z != 6 || rex_e.rex_z != 5 || rex_f.rex_z != 6)
    return 12;
  if (rex_g.rex_z != 7 || REX_CALL.rex_z != 3)
    return 13;
  rex_members rex_m;
  if (rex_m.rex_first.rex_z != 3 || rex_m.rex_second.rex_z != 4)
    return 14;
  return rex_derived().rex_z == 5 ? 0 : 15;
}

int main() {
  int rex_result = rex_allocations();
  return rex_result != 0 ? rex_result : rex_objects();
}
