// Regions that use classes and enumerations of the function around them as
// template arguments, or values of such types.  The outlined functions are
// templates, which don't know what these arguments stand for.
#include <utility>

template <typename T> constexpr int rex_length = sizeof(T);
template <typename T> constexpr int rex_size() { return sizeof(T); }
template <typename T> int rex_first(const T &rex_x) { return rex_x.rex_a; }
template <typename T, typename U> int rex_both(const U &rex_x) {
  return sizeof(T) + rex_x;
}
template <typename T, int N> int rex_times() { return sizeof(T) * N; }
template <typename... T> int rex_count() { return sizeof...(T); }
template <template <typename> class B, typename T> int rex_through() {
  return sizeof(B<T>);
}
template <typename T> T rex_same(T rex_x) { return rex_x; }

template <typename T> struct rex_box {
  T rex_value;
  typedef T rex_type;
  enum { rex_half = sizeof(T) / 2 };
  static constexpr int rex_bytes = sizeof(T);
  static constexpr int rex_more(int rex_n) { return rex_n + sizeof(T); }
  template <typename U> static int rex_cross() {
    return sizeof(T) * 10 + sizeof(U);
  }
  template <typename U> int rex_own(int rex_n) {
    return rex_value.rex_a + sizeof(U) + rex_n;
  }
  int rex_get() const { return rex_value.rex_a; }
};
template <int N> struct rex_number {
  static constexpr int rex_value = N;
  int rex_data[N];
};
template <typename T, int N> struct rex_array {
  T rex_data[N];
  static constexpr int rex_items = N;
};

struct rex_user {
  int rex_base;
  template <typename T> int rex_add(int rex_n) {
    return rex_base + sizeof(T) + rex_n;
  }
  template <typename T> static int rex_shared() { return sizeof(T); }
};

namespace rex_names {
template <typename T> int rex_twice() { return 2 * sizeof(T); }
template <typename T> constexpr int rex_double = 2 * sizeof(T);
} // namespace rex_names

int rex_calls(int rex_n) {
  struct rex_local {
    int rex_a;
    int rex_b;
    rex_local(int rex_x) : rex_a(rex_x), rex_b(1) {}
  };
  int rex_sum = 0;
#pragma rose_outline
  {
    rex_sum += rex_size<rex_local>() + rex_size<rex_local[3]>() +
               rex_size<rex_box<rex_local>>() +
               rex_size<decltype(rex_local(3))>();
    rex_sum += rex_first<rex_local>(rex_local(rex_n)) + rex_both<rex_local>(7);
    rex_sum += rex_names::rex_twice<rex_local>() + rex_times<rex_local, 3>() +
               rex_count<rex_local, int, rex_local>() +
               rex_through<rex_box, rex_local>();
  }
#pragma rose_outline
  {
    int (*rex_f)() = rex_size<rex_local>;
    int (*rex_g)() = &rex_size<rex_local>;
    auto rex_h = [](const rex_local &rex_x) {
      return rex_first<rex_local>(rex_x) + rex_size<rex_local>();
    };
    rex_sum += rex_f() + rex_g() + rex_h(rex_local(4));
  }
  return rex_sum;
}

int rex_members(int rex_n) {
  struct rex_local {
    int rex_a;
    int rex_b;
  };
  int rex_sum = 0;
#pragma rose_outline
  {
    rex_sum += rex_box<rex_local>::rex_more(4) + rex_box<rex_local>::rex_bytes +
               rex_box<rex_local>::rex_cross<int>() +
               rex_box<int>::rex_cross<rex_local>() +
               rex_box<rex_local>::rex_cross<rex_local>();
    rex_box<rex_local> rex_b = {{rex_n, 1}};
    rex_sum += rex_b.rex_own<rex_local>(3) + rex_b.rex_own<int>(3);
    rex_user rex_u = {5}, *rex_p = &rex_u;
    rex_sum += rex_u.rex_add<rex_local>(1) + rex_p->rex_add<rex_local[2]>(2) +
               rex_u.rex_shared<rex_local>() +
               rex_user::rex_shared<rex_local>();
  }
  return rex_sum;
}

int rex_values(int rex_n) {
  struct rex_local {
    int rex_a;
    int rex_b;
    enum { rex_four = 4 };
    static constexpr int rex_five() { return 5; }
  };
  enum rex_kind { rex_none, rex_three = 3 };
  enum class rex_scoped { rex_two = 2 };
  int rex_sum = 0;
#pragma rose_outline
  {
    int rex_c[rex_length<rex_local>], rex_d[2][rex_box<rex_local>::rex_half];
    int rex_e[rex_local::rex_four], rex_f[rex_local::rex_five()];
    int rex_g[rex_three], rex_h[(int)rex_scoped::rex_two];
    const int *rex_i = &rex_length<rex_local>;
    typedef int rex_row[rex_size<rex_local>()];
    rex_row rex_j;
    rex_sum += sizeof(rex_c) + sizeof(rex_d) + sizeof(rex_e) + sizeof(rex_f) +
               sizeof(rex_g) + sizeof(rex_h) + *rex_i + sizeof(rex_j);
    static_assert(rex_length<rex_local> == 2 * sizeof(int), "two members");
  }
#pragma rose_outline
  {
    rex_number<rex_length<rex_local>> rex_k;
    rex_number<rex_size<rex_local>()> rex_l;
    rex_array<rex_local, rex_length<rex_local>> rex_m;
    rex_box<rex_local>::rex_type rex_o = {1, 2};
    typedef rex_box<rex_local> rex_name;
    rex_sum += sizeof(rex_k) + sizeof(rex_l) + sizeof(rex_m) + rex_o.rex_b +
               rex_name::rex_bytes + rex_names::rex_double<rex_local> +
               rex_number<rex_box<rex_local>::rex_bytes>::rex_value +
               rex_array<rex_local, rex_three>::rex_items;
  }
  switch (rex_n) {
  case 8:
#pragma rose_outline
  {
    switch (rex_n) {
    case rex_length<rex_local>:
      rex_sum += 1;
      break;
    default:
      rex_sum += 1000;
    }
  } break;
  default:
    break;
  }
  return rex_sum;
}

// The variables around the region have such types.
int rex_captured() {
  struct rex_local {
    int rex_a;
    int rex_b;
  };
  int rex_sum = 0;
  int rex_c[rex_length<rex_local>], (*rex_d)[rex_box<rex_local>::rex_half];
  rex_number<rex_size<rex_local>()> rex_e;
  rex_array<rex_local, rex_length<rex_local>> rex_f;
  rex_box<rex_local>::rex_type rex_g = {1, 2};
#pragma rose_outline
  {
    rex_sum += sizeof(rex_c) + sizeof(*rex_d) + sizeof(rex_e) + sizeof(rex_f) +
               rex_g.rex_b;
  }
  return rex_sum;
}

// One declaration has several variables or members with such types.
int rex_several(int rex_n) {
  struct rex_local {
    int rex_a;
    int rex_b;
  };
  int rex_sum = 0;
#pragma rose_outline
  {
    struct rex_inner {
      int rex_c[sizeof(rex_local)] = {1, 2}, rex_d = 4;
      rex_array<rex_local, 2> rex_e[rex_length<rex_local>], *rex_f;
    };
    rex_inner rex_g, rex_h = rex_g;
    rex_h.rex_e[7].rex_data[1].rex_b = rex_n;
    rex_sum += sizeof(rex_h) + rex_h.rex_c[1] + rex_h.rex_d +
               rex_h.rex_e[7].rex_data[1].rex_b;
  }
#pragma rose_outline
  {
    rex_number<2> rex_k[rex_length<rex_local>], rex_l = {{rex_n, 1}};
    rex_array<rex_local, 1> rex_m[rex_length<rex_array<rex_local, 1>>],
        *rex_o = rex_m;
    rex_k[7] = rex_l;
    rex_o->rex_data[0].rex_a = 3;
    rex_sum += sizeof(rex_k) + rex_k[7].rex_data[0] + sizeof(rex_m) +
               rex_m[0].rex_data[0].rex_a;
    for (int rex_i = 0, rex_q[sizeof(rex_local)] = {1, 5}; rex_i < 2; ++rex_i)
      rex_sum += rex_q[rex_i];
  }
#pragma rose_outline
  {
    auto rex_r = [](int (&rex_s)[rex_length<rex_local>], int rex_t) {
      int rex_u[rex_length<rex_local>] = {rex_t}, rex_v = 1;
      return rex_s[1] + rex_u[0] + rex_v;
    };
    typedef int rex_row[sizeof(rex_local)], *rex_pointer;
    rex_row rex_w = {1, 2};
    rex_pointer rex_z = rex_w;
    rex_sum += rex_r(rex_w, rex_n) + rex_z[1];
  }
  return rex_sum;
}

// Each copy adds one.  The regions must make the same copies as the source.
int rex_copies() {
  struct rex_local {
    int rex_a;
    rex_local(int rex_x) : rex_a(rex_x) {}
    rex_local(const rex_local &rex_o) : rex_a(rex_o.rex_a + 1) {}
    rex_local(rex_local &&rex_o) : rex_a(rex_o.rex_a) {}
    rex_local &operator=(const rex_local &) = default;
  };
  int rex_sum = 0;
  rex_local rex_x(4);
  rex_box<rex_local> rex_b = {rex_local(40)};
#pragma rose_outline
  {
    rex_local rex_c = rex_x, rex_d(rex_x), rex_e{rex_x};
    rex_local rex_f = rex_same(rex_x), rex_g = std::move(rex_x);
    rex_local *rex_h = new rex_local(rex_c);
    rex_local rex_i[2] = {rex_x, rex_c};
    rex_sum += rex_c.rex_a + rex_d.rex_a + rex_e.rex_a + rex_f.rex_a +
               rex_g.rex_a + rex_h->rex_a + rex_i[1].rex_a;
    delete rex_h;
  }
#pragma rose_outline
  {
    rex_box<rex_local> rex_c = rex_b, rex_d(rex_b), rex_e{rex_b};
    rex_box<rex_local> rex_f = rex_sum > 0 ? rex_b : rex_same(rex_b);
    const rex_box<rex_local> &rex_g = rex_b;
    rex_box<rex_local> rex_h = rex_g;
    struct rex_inner {
      rex_box<rex_local> rex_m;
    };
    rex_inner rex_i = {rex_b}, rex_j = rex_i;
    rex_sum += rex_c.rex_get() + rex_d.rex_get() + rex_e.rex_get() +
               rex_f.rex_get() + rex_h.rex_get() + rex_j.rex_m.rex_get();
  }
#pragma rose_outline
  {
    auto rex_c = [=]() { return rex_b.rex_get(); };
    auto rex_d = [rex_v = rex_b]() { return rex_v.rex_get(); };
    auto rex_e = [&]() {
      rex_box<rex_local> rex_z = rex_b;
      return rex_z;
    };
    auto rex_f = [](rex_box<rex_local> rex_p) { return rex_p.rex_get(); };
    rex_sum += rex_c() + rex_d() + rex_e().rex_get() + rex_f(rex_b);
  }
#pragma rose_outline
  {
    rex_b = rex_box<rex_local>{rex_local(5)};
    rex_x = rex_local{6};
    rex_sum += rex_b.rex_get() + rex_x.rex_a;
  }
  return rex_sum;
}

int main() {
  if (sizeof(int) != 4)
    return 0;
  if (rex_calls(3) != 145)
    return 1;
  if (rex_members(3) != 317)
    return 2;
  if (rex_values(8) != 326)
    return 3;
  if (rex_captured() != 146)
    return 4;
  if (rex_copies() != 458)
    return 5;
  if (rex_several(3) != 333)
    return 6;
  return 0;
}
