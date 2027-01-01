// Members of a class that only `decltype(variable)::` can name

template <typename T> struct rex_box {
  typedef T rex_type;
  typedef int rex_number;
  T rex_item;
  struct rex_inner {
    int rex_z;
    struct rex_deep {
      int rex_d;
    };
  };
  template <typename U> struct rex_again {
    typedef U rex_type;
    U rex_u;
  };
};

#define REX_VARIABLE rex_v
#define REX_NUMBER decltype(rex_v)::rex_number
#define REX_OF(x) decltype(x)::

rex_box<int> rex_global = {1};

decltype(rex_global)::rex_number rex_plain(int rex_n) { return rex_n; }
auto rex_trailing(int rex_n) -> decltype(::rex_global)::rex_inner {
  return {rex_n};
}
template <typename T> typename decltype(rex_box<T>())::rex_type rex_same(T t) {
  return t;
}

struct rex_owner {
  decltype(rex_global)::rex_number rex_first();
  static decltype(rex_global)::rex_again<long>::rex_type rex_second();
};
decltype(rex_global)::rex_number rex_owner::rex_first() { return 1; }
decltype(rex_global)::rex_again<long>::rex_type rex_owner::rex_second() {
  return 2;
}

int rex_functions() {
  auto rex_f = [](int rex_n) { return rex_n + 1; };
  rex_box<decltype(rex_f)> rex_v = {rex_f};
  struct rex_local {
    static decltype(rex_v)::rex_number rex_a(int rex_n) { return rex_n; }
    static auto rex_b(int rex_n) -> decltype(rex_v)::rex_number {
      return rex_n;
    }
    static const decltype(rex_v)::rex_inner &
    rex_c(const decltype(rex_v)::rex_inner &rex_i) {
      return rex_i;
    }
    static decltype(rex_v)::rex_inner::rex_deep rex_d(int rex_n) {
      return {rex_n};
    }
    static decltype(rex_v)::rex_again<long>::rex_type rex_e(int rex_n) {
      return rex_n;
    }
    static decltype(REX_VARIABLE)::rex_number rex_g(int rex_n) { return rex_n; }
    static REX_NUMBER rex_h(int rex_n) { return rex_n; }
    static REX_OF(rex_v) rex_number rex_i(int rex_n) { return rex_n; }
    operator decltype(rex_v)::rex_number() const { return 4; }
  } rex_object;
  auto rex_j = [](int rex_n) -> decltype(rex_v)::rex_again<long>::rex_type {
    return rex_n;
  };
  if (rex_local::rex_a(1) != 1 || rex_local::rex_b(2) != 2)
    return 1;
  if (rex_local::rex_c({3}).rex_z != 3 || rex_local::rex_d(4).rex_d != 4)
    return 2;
  if (rex_local::rex_e(5) != 5 || rex_local::rex_g(6) != 6)
    return 3;
  if (rex_local::rex_h(7) != 7 || rex_local::rex_i(8) != 8)
    return 4;
  return rex_object == 4 && rex_j(9) == 9 ? 0 : 5;
}

int rex_variables() {
  auto rex_f = [](int rex_n) { return rex_n + 1; };
  rex_box<decltype(rex_f)> rex_v = {rex_f};
  REX_NUMBER rex_a = 1;
  decltype(REX_VARIABLE)::rex_number rex_b = 2;
  decltype(rex_v)::rex_again<long>::rex_type rex_c = 3;
  typedef REX_NUMBER rex_same_number;
  rex_same_number rex_d = static_cast<REX_NUMBER>(4.5);
  struct {
    REX_NUMBER rex_e;
  } rex_s = {5};
  return rex_a + rex_b + rex_c + rex_d + rex_s.rex_e == 15 ? 0 : 6;
}

int main() {
  rex_owner rex_o;
  if (rex_plain(1) + rex_trailing(2).rex_z + rex_same(3) != 6)
    return 7;
  if (rex_o.rex_first() + rex_owner::rex_second() != 3)
    return 8;
  int rex_result = rex_functions();
  return rex_result != 0 ? rex_result : rex_variables();
}
