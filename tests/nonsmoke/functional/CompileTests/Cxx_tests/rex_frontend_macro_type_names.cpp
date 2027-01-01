// Macros that name a type with its qualifier, used in casts and new expressions

template <typename T> struct rex_box {
  typedef int rex_number;
  struct rex_inner {
    int rex_z;
    rex_inner(int rex_a) : rex_z(rex_a) {}
  };
  template <typename U> struct rex_again {
    typedef U rex_type;
  };
};
namespace rex_space {
typedef int rex_number;
struct rex_point {
  int rex_x;
};
enum rex_kind { rex_one = 1 };
namespace rex_deep {
struct rex_point {
  int rex_y;
};
} // namespace rex_deep
} // namespace rex_space
// Without their qualifiers, the names would lead here.
struct rex_number {
  int rex_wrong;
};
struct rex_point {
  int rex_wrong;
};

#define REX_NUMBER rex_space::rex_number
#define REX_GLOBAL ::rex_space::rex_number
#define REX_CONST const rex_space::rex_number
#define REX_MEMBER rex_box<int>::rex_number
#define REX_INNER rex_box<int>::rex_inner
#define REX_ALIAS REX_INNER
#define REX_AGAIN(T) rex_box<T>::rex_again<T>::rex_type
#define REX_POINT rex_space::rex_point
#define REX_DEEP ::rex_space::rex_deep::rex_point
#define REX_REFERENCE rex_space::rex_point &
#define REX_ENUM enum rex_space::rex_kind
#define REX_FUNCTION rex_box<int>::rex_number (*)(int)
#define REX_ARRAY rex_box<int>::rex_number[2]
#define REX_STEP(v, n) static_cast<rex_box<int>::rex_number>((v) + (n))
#define REX_DEPENDENT typename rex_box<T>::rex_number

int rex_same(int rex_n) { return rex_n; }

template <typename T> int rex_dependent(T rex_t) {
  return static_cast<REX_DEPENDENT>(rex_t) + (REX_DEPENDENT)rex_t +
         REX_DEPENDENT(3);
}

int rex_casts() {
  if ((REX_NUMBER)2.5 != 2 || static_cast<REX_GLOBAL>(3.5) != 3)
    return 1;
  if (REX_NUMBER(4.5) != 4 || static_cast<REX_CONST>(5.5) != 5)
    return 2;
  if ((REX_MEMBER)2.5 != 2 || static_cast<REX_MEMBER>(3.5) != 3)
    return 3;
  if (REX_MEMBER(4.5) != 4 || sizeof(REX_MEMBER) != sizeof(int))
    return 4;
  if (static_cast<REX_AGAIN(int)>(2.5) != 2 || REX_AGAIN(long)(3) != 3)
    return 5;
  if (REX_ALIAS(6).rex_z != 6 || static_cast<REX_INNER>(7).rex_z != 7)
    return 6;
  if (((REX_FUNCTION)rex_same)(8) != 8 || (REX_ENUM)1 != rex_space::rex_one)
    return 7;
  if (REX_STEP(2, 3) != 5 || rex_dependent(2.5) != 7)
    return 8;
  const REX_POINT rex_p = REX_POINT{9};
  if (const_cast<REX_REFERENCE>(rex_p).rex_x != 9)
    return 9;
  return REX_DEEP{10}.rex_y == 10 ? 0 : 10;
}

int rex_allocations() {
  REX_NUMBER *rex_a = new REX_NUMBER(2);
  REX_MEMBER *rex_b = new REX_MEMBER(3);
  rex_space::rex_deep::rex_point *rex_c = new REX_DEEP{4};
  int *rex_d = new REX_ARRAY{5, 6};
  REX_INNER *rex_e = new REX_ALIAS(7);
  int rex_sum = *rex_a + *rex_b + rex_c->rex_y + rex_d[1] + rex_e->rex_z;
  delete rex_a;
  delete rex_b;
  delete rex_c;
  delete[] rex_d;
  delete rex_e;
  return rex_sum == 22 ? 0 : 11;
}

int main() {
  int rex_result = rex_casts();
  return rex_result != 0 ? rex_result : rex_allocations();
}
